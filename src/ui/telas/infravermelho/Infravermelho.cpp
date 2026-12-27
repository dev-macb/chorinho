#include "Infravermelho.h"
#include "services/armazenamento/TarefaSD.h"
#include "services/conectividade/Infravermelho.h"
#include "services/conectividade/PerfisIR.h"
#include "services/sistema/Entrada.h"
#include "ui/componentes/Confirmacao.h"
#include "ui/componentes/Grade.h"
#include "ui/componentes/Lista.h"
#include <core/interface/Grade.h>

namespace Menu {
namespace ControleIR {
    using namespace Infravermelho;
    using EstadoIR = Infravermelho::Estado;
    namespace {
        enum class Tela { Fechada, Lista, Codigo, Lendo, Cancelando, Perfis, Grade, Comandos, Erro };
        constexpr BotaoGrade destinos[] = {
            {"Enviar código", Icones::CodigoIR}, {"TV", Icones::Televisor},
            {"Som", Icones::AltoFalante}, {"Ar-condicionado", Icones::ArCondicionado}
        };
        constexpr unsigned quantidade = sizeof destinos / sizeof *destinos;
        // Na ordem de Infravermelho::Funcao. O som usa só os quatro primeiros.
        constexpr BotaoGrade controles[] = {
            {"Ligar", Icones::LigarIR}, {"Mudo", Icones::MudoIR}, {"Vol+", Icones::VolumeMais},
            {"Vol−", Icones::VolumeMenos}, {"Canal ◀", Icones::CanalAnterior}, {"Canal ▶", Icones::CanalSeguinte}
        };

        Tela tela = Tela::Fechada;
        unsigned destino = 0, linhaPerfil = 0, focoComando = 0;
        Cartao::TarefaSD tarefa;
        PerfisIR::Resultado resultado;
        CatalogoPerfis catalogo;
        Perfil perfil;
        // A última escolha de cada aparelho recebe o foco até reiniciar.
        std::string ultimos[3];
        bool abrindoPerfil = false;
        uint64_t teclasAnteriores = 0;
        Formulario formulario;

        // A primeira linha do menu é Enviar código.
        Aparelho aparelho() { return Aparelho(destino - 1); }

        bool listarPerfis() {
            resultado = PerfisIR::listar(aparelho(), catalogo);
            return resultado == PerfisIR::Resultado::Pronto;
        }

        bool abrirPerfil() {
            resultado = PerfisIR::abrir(aparelho(), catalogo.nomes[linhaPerfil], perfil);
            return resultado == PerfisIR::Resultado::Pronto;
        }

        void iniciarLeitura(bool abrir) {
            abrindoPerfil = abrir;
            tela = Tela::Lendo;
            if (tarefa.iniciar(Cartao::Operacao::Ler, abrir ? abrirPerfil : listarPerfis, millis())) return;
            resultado = PerfisIR::Resultado::Falha;
            tela = Tela::Erro;
        }

        void voltarDaLeitura() { tela = abrindoPerfil ? Tela::Perfis : Tela::Lista; }

        // Enquanto a tarefa roda, catálogo e perfil pertencem a ela.
        bool verificarLeitura() {
            if (!tarefa.ocupada()) return false;
            switch (tarefa.consultar(millis(), 0)) {
                case Cartao::Situacao::Aguardar:
                case Cartao::Situacao::Exibir: return false;
                case Cartao::Situacao::Cancelada: voltarDaLeitura(); return true;
                case Cartao::Situacao::Falha: tela = Tela::Erro; return true;
                case Cartao::Situacao::Sucesso: break;
            }
            auto& ultimo = ultimos[unsigned(aparelho())];
            if (abrindoPerfil) {
                ultimo = catalogo.nomes[linhaPerfil];
                focoComando = 0;
                tela = aparelho() == Aparelho::Ar ? Tela::Comandos : Tela::Grade;
            } else {
                linhaPerfil = catalogo.posicao(ultimo);
                tela = Tela::Perfis;
            }
            return true;
        }

        const char* status(EstadoIR estado) {
            switch (estado) {
                case EstadoIR::Enviando: return "Enviando…";
                case EstadoIR::Enviado: return "Enviado";
                case EstadoIR::Falha: return "Falha";
                case EstadoIR::Cancelado: return "Cancelado";
                default: return "";
            }
        }

        const char* motivoEmissor() {
            switch (emissor().falha) {
                case Falha::Inicializacao: return "Falha ao iniciar o emissor";
                case Falha::Hardware: return "Falha no periférico IR";
                case Falha::Prazo: return "Tempo de transmissão esgotado";
                default: return "";
            }
        }

        void cabecalhoIR(bool completo) {
            constexpr int esquerdaStatus = 128;
            if (completo) {
                const char* titulo = tela == Tela::Lista ? "Infravermelho" : destinos[destino].rotulo;
                cabecalho(formulario.confirmando ? "Confirmar envio" : titulo);
            } else {
                M5Cardputer.Display.fillRect(esquerdaStatus, 0, Layout::largura - esquerdaStatus,
                                             alturaCabecalho, Tema::fundo);
            }
            const auto& ir = emissor();
            const char* disponibilidade = ir.disponivel ? "Disponível" : "Indisponível";
            const char* envio = status(ir.estado);
            char mensagem[40];
            snprintf(mensagem, sizeof mensagem, "%s%s%s", disponibilidade, *envio ? " · " : "", envio);
            escrever(mensagem, 181, 4, 106, ir.falha == Falha::Nenhuma ? Tema::texto : Tema::perigo);
        }

        void lista(Linhas linhas = {}) {
            for (unsigned i = 0; i < quantidade; ++i) {
                if (linhas.inclui(i)) linhaLista(i, i == destino, destinos[i].icone, destinos[i].rotulo);
            }
            if (linhas.completa()) rolagemLista(0, quantidade);
            dica("↑↓ escolher   Enter: abrir   Esc: voltar");
        }

        void perfis(Linhas linhas = {}) {
            const unsigned total = catalogo.nomes.size();
            if (!total) {
                char origem[64];
                snprintf(origem, sizeof origem, "Copie arquivos .ir para %s", PerfisIR::pasta(aparelho()));
                centralizar("Nenhum perfil no cartão", 45, Tema::texto, Layout::Fonte::destaque);
                centralizar(origem, 72, Tema::secundario);
                dica("Enter: ler de novo   Esc: voltar");
                return;
            }
            const unsigned inicio = inicioLista(linhaPerfil);
            for (unsigned i = inicio; i < total && i < inicio + linhasVisiveis; ++i)
                if (linhas.inclui(i - inicio))
                    linhaLista(i - inicio, i == linhaPerfil, destinos[destino].icone, catalogo.nomes[i].c_str());
            if (linhas.completa()) rolagemLista(inicio, total);
            dica(catalogo.cortado ? "Limite: 64 perfis   Enter: abrir   Esc: voltar"
                                  : "↑↓ escolher perfil   Enter: abrir   Esc: voltar");
        }

        Icones::Simbolo iconeComando(const std::string& nome) {
            struct Regra { const char* trecho; Icones::Simbolo icone; };
            static constexpr Regra regras[] = {
                {"swing", Icones::Swing}, {"fan", Icones::Ventilador}, {"vent", Icones::Ventilador},
                {"mod", Icones::ModoIR}, {"ligar", Icones::LigarIR}, {"power", Icones::LigarIR}
            };
            const auto texto = normalizar(nome);
            for (const auto& regra : regras)
                if (texto.find(regra.trecho) != std::string::npos) return regra.icone;
            return texto == "on" || texto == "off" ? Icones::LigarIR : Icones::CodigoIR;
        }

        void dicaComando() {
            const auto& comando = perfil.comandos[focoComando];
            if (!emissor().disponivel) dica("Emissor indisponível   Esc: voltar");
            else if (comando.nome.empty()) dica("Este perfil não tem o comando   Esc: voltar");
            else if (!comando.onda.pronto()) dica("Sinal sem suporte   Esc: voltar");
            else if (perfil.cortado) dica("Perfil grande, lido em parte   Enter: enviar");
            else dica("Enter: enviar   Esc: perfis");
        }

        void comandos(Linhas linhas = {}) {
            const unsigned total = perfil.comandos.size();
            const unsigned inicio = inicioLista(focoComando);
            for (unsigned i = inicio; i < total && i < inicio + linhasVisiveis; ++i) {
                if (!linhas.inclui(i - inicio)) continue;
                const auto& comando = perfil.comandos[i];
                linhaLista(i - inicio, i == focoComando, iconeComando(comando.nome), comando.nome.c_str(),
                           comando.onda.pronto() ? nullptr : "Sem suporte");
            }
            if (linhas.completa()) rolagemLista(inicio, total);
            dicaComando();
        }

        void celula(unsigned item) {
            botaoGrade(item, perfil.comandos.size(), controles[item], item == focoComando,
                       emissor().disponivel && perfil.comandos[item].onda.pronto());
        }

        const char* motivoLeitura() {
            switch (resultado) {
                case PerfisIR::Resultado::SemCartao: return "Cartão indisponível";
                case PerfisIR::Resultado::Invalido: return "Arquivo .ir inválido";
                case PerfisIR::Resultado::SemComandos: return "Nenhum comando aceito";
                default: return "Erro ao ler o cartão";
            }
        }

        void campo(unsigned linha) {
            static constexpr const char* rotulos[] = {"Protocolo", "Endereço", "Comando"};
            static constexpr Icones::Simbolo icones[] = {Icones::Infravermelho, Icones::Editar, Icones::CodigoIR};
            linhaLista(linha, linha == formulario.foco, icones[linha], rotulos[linha]);
            const char* valor = nome(formulario.protocolo);
            auto cor = emissor().disponivel ? Tema::texto : Tema::desabilitado;
            uint16_t numero;
            if (linha == Formulario::Endereco) {
                valor = formulario.endereco.texto();
                if (!formulario.enderecoValido(numero)) cor = Tema::perigo;
            } else if (linha == Formulario::Comando) {
                valor = formulario.comando.texto();
                if (!formulario.comandoValido(numero)) cor = Tema::perigo;
            }
            escrever(*valor ? valor : "—", 174, Layout::Lista::y(linha) + 3, 96, cor, Layout::Fonte::titulo);
        }

        void avisoFormulario() {
            constexpr int y = Layout::Lista::y(3);
            limparFaixa(y, Layout::Lista::altura);
            const char* mensagem = nullptr;
            using Aviso = Formulario::Aviso;
            switch (formulario.aviso) {
                case Aviso::HexInvalido: mensagem = "Corrija o endereço e o comando hex"; break;
                case Aviso::EmissorIndisponivel: mensagem = motivoEmissor(); break;
                case Aviso::Enviando: mensagem = "Transmissão em andamento"; break;
                case Aviso::Limite: mensagem = "Campo cheio. Use Backspace para apagar"; break;
                case Aviso::Nenhum: break;
            }
            if (!mensagem && emissor().falha != Falha::Nenhuma) mensagem = motivoEmissor();
            if (mensagem) {
                centralizar(mensagem, y + 4, Tema::perigo);
            } else {
                const bool estendido = formulario.protocolo == Protocolo::NecEstendido;
                centralizar(estendido ? "Hex · End. até 4 dígitos · Cmd. até 2"
                                      : "Hex · End. e cmd. até 2 dígitos", y + 4, Tema::secundario);
            }
        }

        void dicaFormulario() {
            if (emissor().estado == EstadoIR::Enviando) dica("Esc: cancelar transmissão");
            else if (formulario.foco == Formulario::ProtocoloIR)
                dica("◀▶ protocolo   Enter: revisar   Esc: voltar");
            else dica("Digite em hex   Enter: revisar   Esc: voltar");
        }

        void desenharConfirmacao() {
            const auto codigo = formulario.pendente;
            char detalhe[48];
            snprintf(detalhe, sizeof detalhe, "0x%0*X/0x%02X (%s)?", int(digitosEndereco(codigo.protocolo)),
                     unsigned(codigo.endereco), unsigned(codigo.comando), nome(codigo.protocolo));
            confirmar("Transmitir", detalhe, "Transmitir", formulario.escolha.selecionado);
        }

        bool tratarFormulario(Acao acao, char c) {
            using Efeito = Formulario::Efeito;
            const auto focoAntes = formulario.foco;
            const auto protocoloAntes = formulario.protocolo;
            const auto avisoAntes = formulario.aviso;
            const bool escolhaAntes = formulario.escolha.selecionado;
            const bool editou = c && formulario.editar(c);
            switch (formulario.aplicar(acao, emissor())) {
                case Efeito::Sair: tela = Tela::Lista; return true;
                case Efeito::Transmitir: transmitir(formulario.pendente); return true;
                case Efeito::AbrirConfirmacao:
                case Efeito::FecharConfirmacao: return true;
                case Efeito::CancelarEnvio: cancelar(); return false;
                case Efeito::Nenhum: break;
            }
            if (formulario.confirmando) {
                if (escolhaAntes != formulario.escolha.selecionado) {
                    UI_PARCIAL();
                    confirmar("", "", "Transmitir", formulario.escolha.selecionado, false, true);
                }
                return false;
            }
            const bool mudouProtocolo = protocoloAntes != formulario.protocolo;
            const bool mudouFoco = focoAntes != formulario.foco;
            if (mudouFoco || editou || mudouProtocolo) {
                const unsigned outro = mudouProtocolo ? Formulario::Endereco : focoAntes;
                atualizarLinhas({outro, formulario.foco}, [](Linhas linhas) {
                    for (unsigned i = 0; i < Formulario::Total; ++i) if (linhas.inclui(i)) campo(i);
                    dicaFormulario();
                });
            }
            if (mudouProtocolo || avisoAntes != formulario.aviso) {
                UI_PARCIAL();
                avisoFormulario();
            }
            return false;
        }

        // Retorna true quando a tela precisa ser refeita, como na mudança de página.
        template<class Desenhar>
        bool percorrer(unsigned& foco, unsigned total, Acao acao, Desenhar desenharLinhas) {
            if (total < 2 || (acao != Acao::Cima && acao != Acao::Baixo)) return false;
            const unsigned anterior = foco;
            foco = (foco + (acao == Acao::Cima ? total - 1 : 1)) % total;
            const auto linhas = Linhas::mudanca(anterior, foco);
            if (linhas.completa()) return true;
            atualizarLinhas(linhas, desenharLinhas);
            return false;
        }

        bool tratarComandos(Acao acao) {
            if (acao == Acao::Voltar) {
                tela = Tela::Perfis;
                return true;
            }
            if (acao == Acao::Confirmar) {
                transmitir(perfil.comandos[focoComando].onda);
                return false;
            }
            if (tela == Tela::Comandos) return percorrer(focoComando, perfil.comandos.size(), acao, comandos);
            const unsigned anterior = focoComando;
            focoComando = moverGrade(focoComando, perfil.comandos.size(), acao);
            if (anterior != focoComando) {
                UI_PARCIAL();
                auto& lcd = M5Cardputer.Display;
                lcd.startWrite();
                celula(anterior);
                celula(focoComando);
                limparRodape();
                dicaComando();
                lcd.endWrite();
            }
            return false;
        }

        bool tratarPerfil(Acao acao) {
            const bool voltar = acao == Acao::Voltar, confirmou = acao == Acao::Confirmar;
            switch (tela) {
                case Tela::Lendo:
                    if (!voltar) return false;
                    tarefa.cancelarLeitura();
                    tela = Tela::Cancelando;
                    return true;
                case Tela::Erro:
                    if (voltar) voltarDaLeitura();
                    else if (confirmou) iniciarLeitura(abrindoPerfil);
                    return voltar || confirmou;
                case Tela::Perfis:
                    if (voltar) tela = Tela::Lista;
                    else if (confirmou) iniciarLeitura(!catalogo.nomes.empty());
                    else return percorrer(linhaPerfil, catalogo.nomes.size(), acao, perfis);
                    return true;
                case Tela::Grade:
                case Tela::Comandos: return tratarComandos(acao);
                default: return false;
            }
        }

        bool tratar(Acao acao, char c = 0) {
            if (tela == Tela::Codigo) return tratarFormulario(acao, c);
            if (tela == Tela::Lista) {
                if (acao == Acao::Voltar) {
                    // Fora da tela, ninguém acompanharia o fim de um envio.
                    cancelar();
                    catalogo = {};
                    perfil = {};
                    tela = Tela::Fechada;
                    return true;
                }
                if (acao == Acao::Confirmar) {
                    if (destino) iniciarLeitura(false);
                    else tela = Tela::Codigo;
                    return true;
                }
                if (acao == Acao::Cima || acao == Acao::Baixo) {
                    const unsigned anterior = destino;
                    destino = (destino + (acao == Acao::Cima ? quantidade - 1 : 1)) % quantidade;
                    atualizarLinhas(Linhas::mudanca(anterior, destino), lista);
                }
                return false;
            }
            return tratarPerfil(acao);
        }

        Acao acaoDaTecla(int base) {
            switch (base) {
                case '`': return Acao::Voltar;
                case Entrada::Enter: return Acao::Confirmar;
                case ';': return Acao::Cima;
                case '.': return Acao::Baixo;
                case ',': return Acao::Esquerda;
                case '/': return Acao::Direita;
                default: return Acao::Nenhuma;
            }
        }

        bool tratarTeclas() {
            const auto atuais = Entrada::mapa();
            const auto novas = atuais & ~teclasAnteriores;
            teclasAnteriores = atuais;
            if (!novas) return false;
            const auto fn = Entrada::estado().fn;
            for (unsigned i = 0, total = Entrada::quantidade(); i < total; ++i) {
                const auto tecla = Entrada::tecla(i);
                if (!(novas & tecla.mascara)) continue;
                const auto base = tecla.base;
                auto acao = acaoDaTecla(base);
                if (base == Entrada::Backspace && (tela != Tela::Codigo || formulario.confirmando ||
                    formulario.foco == Formulario::ProtocoloIR)) acao = Acao::Voltar;
                if (acao != Acao::Nenhuma) return tratar(acao);
                if (base == Entrada::Backspace) return tratar(Acao::Nenhuma, '\b');
                const auto c = tecla.caractere;
                if (!fn && base != Entrada::Tab && c >= 32 && c <= 126)
                    return tratar(Acao::Nenhuma, char(c));
            }
            return false;
        }
    }

    void sincronizarTeclas() { teclasAnteriores = Entrada::mapa(); }

    void abrir() {
        tela = Tela::Lista;
        destino = 0;
        formulario = {};
        sincronizarTeclas();
    }

    bool aberto() { return tela != Tela::Fechada; }
    void suspender() { cancelar(); }

    void desenhar() {
        UI_TELA("infravermelho");
        cabecalhoIR(true);
        if (tela == Tela::Lista) lista();
        else if (tela == Tela::Codigo) {
            if (formulario.confirmando) desenharConfirmacao();
            else {
                for (unsigned i = 0; i < Formulario::Total; ++i) campo(i);
                rolagemLista(0, Formulario::Total);
                avisoFormulario();
                dicaFormulario();
            }
        } else if (tela == Tela::Perfis) perfis();
        else if (tela == Tela::Comandos) comandos();
        else if (tela == Tela::Grade) {
            for (unsigned i = 0; i < perfil.comandos.size(); ++i) celula(i);
            dicaComando();
        } else if (tela == Tela::Erro) {
            centralizar(motivoLeitura(), 55, Tema::texto, Layout::Fonte::destaque);
            dica("Enter: tentar de novo   Esc: voltar");
        } else {
            centralizar(tela == Tela::Cancelando ? "Cancelando leitura..." :
                        abrindoPerfil ? "Abrindo perfil..." : "Lendo perfis...", 55, Tema::texto);
            if (tela == Tela::Lendo) dica("Esc: cancelar");
        }
    }

    bool atualizar() {
        const Emissor antes = emissor();
        Infravermelho::atualizar();
        if (verificarLeitura()) return true;
        if (tratarTeclas()) return true;
        if (antes.estado != emissor().estado || antes.disponivel != emissor().disponivel) {
            if (antes.disponivel != emissor().disponivel && (tela == Tela::Grade || tela == Tela::Comandos)) return true;
            UI_PARCIAL();
            cabecalhoIR(false);
            if (tela == Tela::Codigo && !formulario.confirmando) {
                if (formulario.aviso == Formulario::Aviso::Enviando) formulario.aviso = Formulario::Aviso::Nenhum;
                if (antes.disponivel != emissor().disponivel) {
                    atualizarLinhas({}, [](Linhas) {
                        for (unsigned i = 0; i < Formulario::Total; ++i) campo(i);
                        dicaFormulario();
                    });
                } else {
                    limparRodape();
                    dicaFormulario();
                }
                avisoFormulario();
            }
        }
        return false;
    }
}
}
