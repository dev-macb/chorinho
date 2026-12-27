#pragma once
#include "OndaIR.h"
#include <algorithm>
#include <cstdlib>
#include <string>
#include <strings.h>

namespace Infravermelho {
    enum class Aparelho { Tv, Som, Ar };
    // A ordem é a dos botões das grades. O som usa só os quatro primeiros.
    enum class Funcao { Ligar, Mudo, VolumeMais, VolumeMenos, CanalAnterior, CanalSeguinte, Nenhuma };

    constexpr unsigned botoes(Aparelho aparelho) {
        return aparelho == Aparelho::Tv ? 6 : aparelho == Aparelho::Som ? 4 : 0;
    }

    struct Comando {
        std::string nome;
        // Fica vazio quando o firmware não consegue transmitir o comando.
        Onda onda;
    };

    // Em TV e som, cada posição é um botão da grade. No ar-condicionado, segue a ordem do arquivo.
    struct Perfil {
        static constexpr size_t maxComandos = 40, maxPulsos = 12000;
        std::vector<Comando> comandos;
        bool cortado = false;

        bool utilizavel() const {
            return std::any_of(comandos.begin(), comandos.end(), [](const Comando& c) { return c.onda.pronto(); });
        }
    };

    // Minúsculas e dígitos, sem separadores. O sinal só vale no fim, como em "Vol+".
    inline std::string normalizar(const std::string& nome) {
        std::string texto;
        for (const char c : nome) {
            if (c >= 'A' && c <= 'Z') texto += char(c + 'a' - 'A');
            else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) texto += c;
        }
        if (!nome.empty() && (nome.back() == '+' || nome.back() == '-')) texto += nome.back();
        return texto;
    }

    // Reconhece as variações mais comuns nas coleções públicas.
    inline Funcao identificar(const std::string& nome) {
        struct Apelido { const char* nome; Funcao funcao; };
        static constexpr Apelido apelidos[] = {
            {"power", Funcao::Ligar}, {"onoff", Funcao::Ligar}, {"poweronoff", Funcao::Ligar},
            {"powertoggle", Funcao::Ligar}, {"pwr", Funcao::Ligar}, {"ligar", Funcao::Ligar},
            {"mute", Funcao::Mudo}, {"muting", Funcao::Mudo}, {"silence", Funcao::Mudo}, {"mudo", Funcao::Mudo},
            {"volup", Funcao::VolumeMais}, {"vol+", Funcao::VolumeMais},
            {"volumeup", Funcao::VolumeMais}, {"volume+", Funcao::VolumeMais},
            {"voldn", Funcao::VolumeMenos}, {"voldown", Funcao::VolumeMenos}, {"vol-", Funcao::VolumeMenos},
            {"volumedown", Funcao::VolumeMenos}, {"volumedn", Funcao::VolumeMenos}, {"volume-", Funcao::VolumeMenos},
            {"chprev", Funcao::CanalAnterior}, {"chdn", Funcao::CanalAnterior}, {"chdown", Funcao::CanalAnterior},
            {"ch-", Funcao::CanalAnterior}, {"channeldown", Funcao::CanalAnterior}, {"channel-", Funcao::CanalAnterior},
            {"chnext", Funcao::CanalSeguinte}, {"chup", Funcao::CanalSeguinte}, {"ch+", Funcao::CanalSeguinte},
            {"channelup", Funcao::CanalSeguinte}, {"channel+", Funcao::CanalSeguinte}
        };
        const auto procurado = normalizar(nome);
        for (const auto& apelido : apelidos)
            if (procurado == apelido.nome) return apelido.funcao;
        return Funcao::Nenhuma;
    }

    // Lê um arquivo .ir do Flipper Zero em blocos, sem guardar as linhas longas dos sinais brutos.
    class LeitorPerfil {
        const Aparelho aparelho;
        Perfil& perfil;
        std::string chave, valor;
        bool noValor = false, emDados = false, valorCheio = false, cabecalho = false;

        std::string nome, protocolo;
        uint32_t endereco = 0, comando = 0;
        bool aproveitar = false, bruto = false;
        Onda rascunho;

        uint32_t numero = 0;
        bool comNumero = false, marca = true;
        size_t total = 0;

        void concluirNumero() {
            if (!comNumero) return;
            if (aproveitar) rascunho.incluir(marca, numero);
            marca = !marca;
            numero = 0;
            comNumero = false;
        }

        // Os bytes vêm em hexadecimal, do menos ao mais significativo.
        static uint32_t lerBytes(const std::string& texto) {
            uint32_t resultado = 0;
            const char* inicio = texto.c_str();
            for (unsigned i = 0; i < 4; ++i) {
                char* fim;
                const unsigned long byte = strtoul(inicio, &fim, 16);
                if (fim == inicio) break;
                resultado |= uint32_t(byte & 0xff) << (8 * i);
                inicio = fim;
            }
            return resultado;
        }

        void iniciarComando() {
            concluirComando();
            nome = valor;
            aproveitar = aparelho == Aparelho::Ar || unsigned(identificar(nome)) < botoes(aparelho);
        }

        void concluirComando() {
            if (!nome.empty() && aproveitar) guardar();
            nome.clear();
            protocolo.clear();
            endereco = comando = 0;
            aproveitar = bruto = false;
            rascunho = {};
        }

        void guardar() {
            if (!bruto) {
                if (!codificar(protocolo.c_str(), endereco, comando, rascunho)) rascunho.pulsos.clear();
            } else if (!rascunho.pronto() || rascunho.pulsos.size() < 8 ||
                       rascunho.frequencia < 20000 || rascunho.frequencia > 60000) {
                // Capturas muito curtas são ruído.
                rascunho.pulsos.clear();
            }
            const auto quantidade = rascunho.pulsos.size();
            if (total + quantidade > Perfil::maxPulsos) {
                perfil.cortado = true;
                return;
            }
            if (aparelho == Aparelho::Ar) {
                if (perfil.comandos.size() == Perfil::maxComandos) {
                    perfil.cortado = true;
                    return;
                }
                perfil.comandos.push_back({nome, rascunho});
            } else {
                // Vale a primeira opção que o firmware consegue transmitir.
                auto& botao = perfil.comandos[unsigned(identificar(nome))];
                if (botao.onda.pronto()) return;
                botao = {nome, rascunho};
            }
            total += quantidade;
        }

        void concluirLinha() {
            if (emDados) concluirNumero();
            else if (noValor) {
                while (!valor.empty() && valor.back() == ' ') valor.pop_back();
                if (chave == "Filetype") cabecalho = valor == "IR signals file" || valor == "IR library file";
                else if (chave == "name") iniciarComando();
                else if (chave == "type") bruto = valor == "raw";
                else if (chave == "protocol") protocolo = valor;
                else if (chave == "address") endereco = lerBytes(valor);
                else if (chave == "command") comando = lerBytes(valor);
                else if (chave == "frequency") rascunho.frequencia = strtoul(valor.c_str(), nullptr, 10);
                else if (chave == "duty_cycle") {
                    const int porcentagem = int(strtof(valor.c_str(), nullptr) * 100 + 0.5f);
                    rascunho.ciclo = std::min(50, std::max(10, porcentagem));
                }
            }
            chave.clear();
            valor.clear();
            noValor = emDados = valorCheio = false;
        }

        void receberValor(char c) {
            if (valor.empty() && c == ' ') return;
            // Corta nomes longos somente entre caracteres UTF-8.
            if (valor.size() >= 44 && (uint8_t(c) & 0xc0) != 0x80) valorCheio = true;
            if (!valorCheio) valor += c;
        }

        void receberDado(char c) {
            if (c < '0' || c > '9') return concluirNumero();
            comNumero = true;
            if (numero < 1000000) numero = numero * 10 + (c - '0');
        }

    public:
        LeitorPerfil(Aparelho tipo, Perfil& destino) : aparelho(tipo), perfil(destino) {
            perfil = {};
            perfil.comandos.resize(botoes(aparelho));
        }

        void receber(const char* texto, size_t tamanho) {
            for (size_t i = 0; i < tamanho; ++i) {
                const char c = texto[i];
                if (c == '\n') concluirLinha();
                else if (c == '\r') continue;
                else if (emDados) receberDado(c);
                else if (noValor) receberValor(c);
                else if (c == ':') {
                    noValor = true;
                    emDados = chave == "data";
                    if (emDados) {
                        rascunho.pulsos.clear();
                        marca = true;
                    }
                } else if (chave.size() < 24) chave += c;
            }
        }

        // Retorna false se o texto não tiver o cabeçalho de um arquivo .ir.
        bool concluir() {
            concluirLinha();
            concluirComando();
            return cabecalho;
        }
    };

    struct CatalogoPerfis {
        static constexpr size_t maximo = 64;
        std::vector<std::string> nomes;
        bool cortado = false;

        // Guarda o nome sem a extensão. Ignora arquivos ocultos e de outros tipos.
        void incluir(const std::string& arquivo) {
            if (arquivo.size() < 4 || arquivo[0] == '.' ||
                strcasecmp(arquivo.c_str() + arquivo.size() - 3, ".ir") != 0) return;
            if (nomes.size() == maximo) cortado = true;
            else nomes.push_back(arquivo.substr(0, arquivo.size() - 3));
        }

        void ordenar() {
            std::sort(nomes.begin(), nomes.end(), [](const std::string& a, const std::string& b) {
                return strcasecmp(a.c_str(), b.c_str()) < 0;
            });
        }

        unsigned posicao(const std::string& nome) const {
            const auto item = std::find(nomes.begin(), nomes.end(), nome);
            return item == nomes.end() ? 0 : item - nomes.begin();
        }
    };
}
