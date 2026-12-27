#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

// Regras da busca e da conexão. Não conhece o driver nem os códigos do SDK.
namespace Wifi {
    constexpr size_t limiteRedes = 32, limiteNome = 32;
    constexpr size_t minimoSenha = 8, maximoSenha = 63;

    enum class Autenticacao { Aberta, Wep, Wpa, Wpa2, WpaWpa2, Wpa3, Wpa2Wpa3, Corporativa, Outra };

    struct Rede {
        std::string nome;  // Bytes originais, usados na conexão. A tela mostra Utf8::legivel(nome).
        int rssi;
        unsigned canal;
        Autenticacao autenticacao;
    };

    inline const char* descrever(Autenticacao autenticacao) {
        switch (autenticacao) {
            case Autenticacao::Aberta: return "Aberta";
            case Autenticacao::Wep: return "WEP";
            case Autenticacao::Wpa: return "WPA";
            case Autenticacao::Wpa2: return "WPA2";
            case Autenticacao::WpaWpa2: return "WPA/WPA2";
            case Autenticacao::Wpa3: return "WPA3";
            case Autenticacao::Wpa2Wpa3: return "WPA2/WPA3";
            case Autenticacao::Corporativa: return "Corporativa";
            default: return "Desconhecida";
        }
    }

    // Devolve nullptr quando o Chorinho pode conectar.
    inline const char* incompatibilidade(Autenticacao autenticacao) {
        switch (autenticacao) {
            case Autenticacao::Wep:
            case Autenticacao::Wpa: return "Proteção antiga e insegura";
            case Autenticacao::Corporativa: return "Exige usuário e senha";
            case Autenticacao::Outra: return "Autenticação não suportada";
            default: return nullptr;
        }
    }

    inline bool pedeSenha(Autenticacao autenticacao) {
        return autenticacao != Autenticacao::Aberta && !incompatibilidade(autenticacao);
    }

    inline bool senhaValida(const char* senha) {
        const size_t tamanho = std::strlen(senha);
        return tamanho >= minimoSenha && tamanho <= maximoSenha &&
               std::all_of(senha, senha + tamanho, [](char c) { return c >= 32 && c <= 126; });
    }

    // Apaga um segredo da memória. O volatile impede o compilador de descartar a escrita.
    inline void apagar(void* dados, size_t tamanho) {
        volatile uint8_t* p = static_cast<uint8_t*>(dados);
        while (tamanho--) *p++ = 0;
    }

    // Formato gravado na NVS. Só guarda redes com senha, pois as abertas não têm o que lembrar.
    struct RedeLembrada {
        static constexpr uint8_t versaoAtual = 1;
        uint8_t versao = versaoAtual;
        char nome[limiteNome + 1] = {};
        char senha[maximoSenha + 1] = {};

        ~RedeLembrada() { apagar(this, sizeof *this); }

        bool montar(const Rede& rede, const char* segredo) {
            if (!pedeSenha(rede.autenticacao) || rede.nome.empty() || rede.nome.size() > limiteNome ||
                rede.nome.find('\0') != std::string::npos || !senhaValida(segredo)) return false;
            std::memset(nome, 0, sizeof nome);
            std::memset(senha, 0, sizeof senha);
            std::memcpy(nome, rede.nome.data(), rede.nome.size());
            std::strcpy(senha, segredo);
            return true;
        }

        bool valida() const {
            return versao == versaoAtual && nome[0] && std::memchr(nome, 0, sizeof nome) &&
                   std::memchr(senha, 0, sizeof senha) && senhaValida(senha);
        }
    };

    // Uma rede aberta com o mesmo nome não conta. A troca entre WPA2 e WPA3 no roteador conta.
    inline bool mesmaRede(const std::string& lembrada, const Rede& rede) {
        return !lembrada.empty() && lembrada == rede.nome && pedeSenha(rede.autenticacao);
    }

    // Descarta redes ocultas, une os pontos da mesma rede e mantém as de sinal mais forte.
    inline void organizar(std::vector<Rede>& redes) {
        redes.erase(std::remove_if(redes.begin(), redes.end(), [](const Rede& rede) {
            // Redes ocultas anunciam o nome vazio ou preenchido com zeros.
            return rede.nome.find_first_not_of('\0') == std::string::npos;
        }), redes.end());
        std::sort(redes.begin(), redes.end(), [](const Rede& a, const Rede& b) {
            if (a.rssi != b.rssi) return a.rssi > b.rssi;
            if (a.nome != b.nome) return a.nome < b.nome;
            if (a.autenticacao != b.autenticacao) return a.autenticacao < b.autenticacao;
            return a.canal < b.canal;
        });
        size_t total = 0;
        for (size_t i = 0; i < redes.size() && total < limiteRedes; ++i) {
            const auto fim = redes.begin() + total;
            const bool repetida = std::any_of(redes.begin(), fim, [&](const Rede& rede) {
                return rede.nome == redes[i].nome && rede.autenticacao == redes[i].autenticacao;
            });
            if (repetida) continue;
            if (total != i) redes[total] = std::move(redes[i]);
            ++total;
        }
        redes.erase(redes.begin() + total, redes.end());
    }

    enum class EstadoBusca { Buscando, Concluida, Falha };

    enum class Falha { Nenhuma, SenhaRecusada, RedeAusente, TempoEsgotado, SemIp, Radio, Perdida, Outra };

    inline const char* descrever(Falha falha) {
        switch (falha) {
            case Falha::Nenhuma: return "";
            case Falha::SenhaRecusada: return "Senha recusada";
            case Falha::RedeAusente: return "Rede não encontrada";
            case Falha::TempoEsgotado: return "Tempo esgotado";
            case Falha::SemIp: return "A rede não forneceu IP";
            case Falha::Radio: return "Falha ao ligar o Wi-Fi";
            case Falha::Perdida: return "Conexão perdida";
            default: return "Falha ao conectar";
        }
    }

    // Etapas de uma conexão. Deve ser usada somente na tarefa do loop().
    // Os eventos do driver não informam a tentativa a que pertencem. Por isso, uma tentativa nova
    // só começa depois que o driver confirma o fim da anterior ou o prazo de encerramento vence.
    class Conexao {
    public:
        enum class Estado { Parada, Conectando, Conectada, Encerrando };
        static constexpr uint32_t prazoConexaoMs = 20000, prazoEncerramentoMs = 2000;

    private:
        Estado etapa = Estado::Parada;
        Falha motivo = Falha::Nenhuma;
        uint32_t inicio = 0;
        bool associada = false;
        bool sdkRepetiu = false;

        void concluir(Falha falha) {
            if (etapa == Estado::Conectando) motivo = falha;
            else if (etapa == Estado::Conectada) motivo = Falha::Perdida;
            etapa = Estado::Parada;
        }

        void encerrarPor(Falha falha, uint32_t agora) {
            etapa = Estado::Encerrando;
            motivo = falha;
            inicio = agora;
        }

    public:
        Estado estado() const { return etapa; }
        // Motivo do último encerramento. Fica vazio quando foi pedido pelo usuário.
        Falha falha() const { return motivo; }

        bool iniciar(uint32_t agora) {
            if (etapa != Estado::Parada) return false;
            etapa = Estado::Conectando;
            motivo = Falha::Nenhuma;
            inicio = agora;
            associada = false;
            return true;
        }

        // Cancela ou desconecta. Quando devolve true, o driver deve ser desconectado.
        bool encerrar(uint32_t agora) {
            if (etapa != Estado::Conectando && etapa != Estado::Conectada) return false;
            encerrarPor(Falha::Nenhuma, agora);
            return true;
        }

        void aoAssociar() {
            if (etapa == Estado::Conectando) associada = true;
        }

        void aoReceberIp() {
            if (etapa == Estado::Conectando) etapa = Estado::Conectada;
        }

        // O driver confirmou uma saída pedida. Durante uma tentativa, o aviso é da conexão anterior.
        void aoSair() {
            if (etapa != Estado::Conectando) concluir(Falha::Nenhuma);
        }

        // Queda ou recusa. Quando devolve true, o driver deve ser desconectado.
        // Na primeira desde o boot, o Arduino-ESP32 conecta de novo sozinho, mesmo com a reconexão
        // desligada. Uma tentativa em curso espera essa repetição. Nos outros casos, ela é interrompida.
        bool aoDesconectar(Falha falha) {
            const bool repetindo = !sdkRepetiu;
            sdkRepetiu = true;
            if (repetindo && etapa == Estado::Conectando) {
                associada = false;
                return false;
            }
            if (!repetindo || etapa != Estado::Encerrando) concluir(falha);
            return true;
        }

        // O rádio não ligou ou foi desligado, então não há evento a esperar.
        void abortar(Falha falha) {
            motivo = falha;
            etapa = Estado::Parada;
        }

        // Confere os prazos. Quando devolve true, o driver deve ser desconectado.
        bool atualizar(uint32_t agora) {
            if (etapa == Estado::Conectando && agora - inicio >= prazoConexaoMs) {
                encerrarPor(associada ? Falha::SemIp : Falha::TempoEsgotado, agora);
                return true;
            }
            if (etapa == Estado::Encerrando && agora - inicio >= prazoEncerramentoMs) etapa = Estado::Parada;
            return false;
        }
    };
}
