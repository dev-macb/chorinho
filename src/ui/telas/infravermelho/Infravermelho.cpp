#include "Infravermelho.h"
#include "services/conectividade/Infravermelho.h"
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
        enum class Tela { Fechada, Lista, Tv, Som, Ar, Codigo };
        constexpr BotaoGrade destinos[] = {
            {"TV", Icones::Televisor}, {"Som", Icones::AltoFalante},
            {"Ar-condicionado", Icones::ArCondicionado}, {"Enviar código", Icones::CodigoIR}
        };
        constexpr Tela telas[] = {Tela::Tv, Tela::Som, Tela::Ar, Tela::Codigo};
        constexpr unsigned quantidade = sizeof destinos / sizeof *destinos;
        constexpr BotaoGrade tv[] = {
            {"Ligar", Icones::LigarIR}, {"Mudo", Icones::MudoIR}, {"Vol+", Icones::VolumeMais},
            {"Vol−", Icones::VolumeMenos}, {"Canal ◀", Icones::CanalAnterior}, {"Canal ▶", Icones::CanalSeguinte}
        };
        constexpr BotaoGrade som[] = {
            {"Ligar", Icones::LigarIR}, {"Mudo", Icones::MudoIR}, {"Vol+", Icones::VolumeMais},
            {"Vol−", Icones::VolumeMenos}
        };
        constexpr BotaoGrade ar[] = {
            {"Ligar", Icones::LigarIR}, {"Modo", Icones::ModoIR}, {"Vent.", Icones::Ventilador},
            {"Swing", Icones::Swing}, {"[⊖  16°C  ⊕]", Icones::TotalSimbolos}
        };
        struct Grade {
            const BotaoGrade* botoes;
            unsigned total;
            template<unsigned N>
            explicit Grade(const BotaoGrade (&itens)[N]) : botoes(itens), total(N) {}
        };

        Tela tela = Tela::Fechada;
        unsigned destino = 0, focoGrade = 0;
        uint64_t teclasAnteriores = 0;
        Formulario formulario;

        Grade grade() {
            if (tela == Tela::Tv) return Grade(tv);
            if (tela == Tela::Som) return Grade(som);
            return Grade(ar);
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

        void celula(Grade itens, unsigned item) {
            botaoGrade(item, itens.total, itens.botoes[item], item == focoGrade, false);
        }

        void dicaGrade() {
            dica(emissor().disponivel ? "Sem perfil de aparelho   Esc: voltar"
                                      : "Emissor indisponível   Esc: voltar");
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

        bool tratar(Acao acao, char c = 0) {
            if (tela == Tela::Codigo) return tratarFormulario(acao, c);
            if (tela == Tela::Lista) {
                if (acao == Acao::Voltar) {
                    tela = Tela::Fechada;
                    return true;
                }
                if (acao == Acao::Confirmar) {
                    tela = telas[destino];
                    focoGrade = 0;
                    return true;
                }
                if (acao == Acao::Cima || acao == Acao::Baixo) {
                    const unsigned anterior = destino;
                    destino = (destino + (acao == Acao::Cima ? quantidade - 1 : 1)) % quantidade;
                    atualizarLinhas(Linhas::mudanca(anterior, destino), lista);
                }
                return false;
            }
            if (acao == Acao::Voltar) {
                tela = Tela::Lista;
                return true;
            }
            const auto itens = grade();
            const unsigned anterior = focoGrade;
            focoGrade = moverGrade(focoGrade, itens.total, acao);
            if (anterior != focoGrade) {
                UI_PARCIAL();
                auto& lcd = M5Cardputer.Display;
                lcd.startWrite();
                celula(itens, anterior);
                celula(itens, focoGrade);
                lcd.endWrite();
            }
            return false;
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
        } else {
            const auto itens = grade();
            for (unsigned i = 0; i < itens.total; ++i) celula(itens, i);
            dicaGrade();
        }
    }

    bool atualizar() {
        const Emissor antes = emissor();
        Infravermelho::atualizar();
        if (tratarTeclas()) return true;
        if (antes.estado != emissor().estado || antes.disponivel != emissor().disponivel) {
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
