#include "Menu.h"
#include <core/Disfarce.h>
#include "ui/bloqueio/Bloqueio.h"
#include "config/Preferencias.h"
#include "config/Arquivo.h"
#include "Explorador.h"
#include "Gravador.h"
#include "TecladoFisico.h"
#include "services/Reprodutor.h"
#include "Diagnostico.h"
#include "Relogio.h"
#include "services/Tempo.h"
#include "services/Ajustes.h"
#include "services/Energia.h"
#include "services/Conectividade.h"
#include "ui/componentes/Lista.h"
#include "Submenus.h"
#include "ui/Tema.h"
#include <core/MenuPrincipal.h>
#include <core/Sistema.h>
#include <M5Cardputer.h>
#include "services/Relogio.h"

namespace {
    using namespace Menu;
    static_assert(sizeof(Icones::categorias) / sizeof(Icones::categorias[0]) == quantidade,
                  "Cada categoria precisa de um ícone");

    Estado estado;
    Bloqueio::Controle disfarce;
    Sistema sistema;
    bool emConectividade = false;
    size_t linhaRadio = 0;
    bool emTela = false;
    PainelTela::Item linhaTela = PainelTela::Brilho;
    bool iniciarBloqueado = false;
    Relogio::Edicao relogio(tm{});
    bool erroPrevia = false;
    bool erroAoSalvar = false;
    Acao anterior = Acao::Nenhuma;
    uint32_t ultimaConsulta = 0;
    Tempo::Aviso avisoVisivel = Tempo::Nenhum;
    uint32_t inicioAviso = 0;

    Acao lerTeclado() {
        auto& teclado = M5Cardputer.Keyboard;
        const auto& teclas = teclado.keysState();
        if (teclas.del || teclado.isKeyPressed('`')) return Acao::Voltar;
        if (teclas.enter) return Acao::Confirmar;
        if (teclado.isKeyPressed(',')) return Acao::Esquerda;
        if (teclado.isKeyPressed('/')) return Acao::Direita;
        if (teclado.isKeyPressed(';')) return Acao::Cima;
        if (teclado.isKeyPressed('.')) return Acao::Baixo;
        if (teclado.isPressed() == 1) {
            if (FerramentaRelogio::aberta()) {
                if (teclado.isKeyPressed('z')) return Acao::Zerar;
                if (teclado.isKeyPressed('r')) return Acao::ReiniciarCiclo;
                if (teclado.isKeyPressed('c')) return Acao::Configurar;
            }
            if (teclado.isKeyPressed('x')) return Acao::LimparTransferencia;
            if (teclado.isKeyPressed('a')) return Acao::Acoes;
            if (!estado.noSubmenu()) {
                for (int i = 0; i < 5; ++i)
                    if (teclado.isKeyPressed('1' + i)) return Acao(int(Acao::Numero1) + i);
            }
        }
        return Acao::Nenhuma;
    }

    void desenharCategoria(size_t indice, int centro, bool selecionada) {
        auto& tela = M5Cardputer.Display;
        const int escala = selecionada ? 4 : 2;
        const auto cor = selecionada ? Tema::destaque : Tema::secundario;
        const auto& icone = Icones::categorias[indice];
        for (int y = 0; y < 16; ++y) {
            for (int x = 0; x < 16; ++x) {
                if (icone[y] & (0x8000 >> x)) {
                    tela.fillRect(centro + (x - 8) * escala, 57 + (y - 8) * escala,
                                  escala, escala, cor);
                }
            }
        }
        if (selecionada) {
            escrever(nomes[indice], centro, 92, 100, Tema::titulo, 1.25f);
        } else {
            escrever(nomes[indice], centro, 94, 64, Tema::secundario);
        }
    }

    void desenharPrincipal() {
        auto& tela = M5Cardputer.Display;
        desenharCategoria(estado.anterior(), 34, false);
        desenharCategoria(estado.categoria(), 120, true);
        desenharCategoria(estado.proxima(), 206, false);

        for (int lado : {-1, 1}) {
            const int x = 120 + lado * 41;
            tela.drawLine(x, 57, x - lado * 5, 52, Tema::destaque);
            tela.drawLine(x, 57, x - lado * 5, 62, Tema::destaque);
        }
        const int linhaPaginacao = tela.height() - 8;
        for (size_t i = 0; i < quantidade; ++i) {
            const int x = 120 + (int(i) - int(quantidade / 2)) * 14;
            if (i == estado.categoria()) {
                tela.fillRoundRect(x - 5, linhaPaginacao - 2, 11, 5, 2, Tema::destaque);
            } else {
                tela.fillCircle(x, linhaPaginacao, 2, Tema::secundario);
            }
        }
    }

    bool tratarAcao(Acao acao) {
        if (acao == Acao::Nenhuma) return false;
        if (FerramentaRelogio::aberta()) return FerramentaRelogio::tratar(acao);
        if (acao == Acao::Confirmar && estado.relogioSelecionado()) {
            FerramentaRelogio::abrir();
            return true;
        }
        if (Gravador::aberto()) return Gravador::tratar(acao);
        if (acao == Acao::Confirmar && estado.gravadorSelecionado()) {
            Gravador::abrir();
            return true;
        }
        if (Diagnostico::aberto()) return Diagnostico::tratar(acao);
        if (acao == Acao::Confirmar && estado.diagnosticoSelecionado()) {
            Diagnostico::abrir();
            return true;
        }
        if (Explorador::aberto()) return Explorador::tratar(acao);
        if (acao == Acao::Confirmar && estado.reprodutorSelecionado()) {
            Explorador::abrirAudio();
            return true;
        }
        if (acao == Acao::Confirmar && (estado.tecladoUsbSelecionado() || estado.tecladoBluetoothSelecionado())) {
            TecladoFisico::abrir(estado.tecladoBluetoothSelecionado() ? TecladoHid::Modo::Bluetooth : TecladoHid::Modo::Usb);
            return true;
        }
        if (acao == Acao::Confirmar && estado.badUsbSelecionado()) {
            Explorador::abrirScripts();
            return true;
        }
        if (acao == Acao::Confirmar && estado.internoSelecionado()) {
            Explorador::abrirInterno();
            return true;
        }
        if (acao == Acao::Confirmar && estado.cartaoSelecionado()) {
            Explorador::abrir();
            return true;
        }
        if (sistema.fase() == Sistema::Fase::DataHora) {
            erroAoSalvar = false;
            switch (acao) {
                case Acao::Voltar: sistema.aplicar(acao); break;
                case Acao::Confirmar:
                    erroAoSalvar = !Relogio::salvar(relogio);
                    if (!erroAoSalvar) sistema.aplicar(acao);
                    break;
                case Acao::Esquerda: relogio.selecionar(-1); break;
                case Acao::Direita: relogio.selecionar(1); break;
                case Acao::Cima: relogio.ajustar(1); break;
                case Acao::Baixo: relogio.ajustar(-1); break;
                default: return false;
            }
            return true;
        }
        if (emConectividade) {
            if (acao == Acao::Voltar || (acao == Acao::Confirmar && !linhaRadio))
                emConectividade = false;
            else if (acao == Acao::Cima) linhaRadio = (linhaRadio + 2) % 3;
            else if (acao == Acao::Baixo) linhaRadio = (linhaRadio + 1) % 3;
            else if (acao == Acao::Confirmar) Conectividade::alternar(radios[linhaRadio - 1]);
            else return false;
            return true;
        }
        if (sistema.fase() != Sistema::Fase::Fechado) {
            if (sistema.fase() == Sistema::Fase::Ocupado) return false;
            const auto pedido = sistema.aplicar(acao);
            if (pedido == Sistema::Pedido::PrepararFormato) {
                Explorador::abrirFormatacao();
                return true;
            }
            if (pedido == Sistema::Pedido::Exportar || pedido == Sistema::Pedido::Importar) {
                Config::transferir(pedido == Sistema::Pedido::Importar);
                return true;
            }
            if (pedido == Sistema::Pedido::Restaurar && !Config::restaurar()) {
                Serial.println("Falha ao restaurar preferencias");
                sistema.falha();
            } else if (pedido == Sistema::Pedido::Restaurar || pedido == Sistema::Pedido::Reiniciar) {
                ESP.restart();
            }
            return true;
        }
        erroPrevia = false;
        if (!emTela) {
            if (acao != Acao::Confirmar) return estado.aplicar(acao);
            if (estado.telaSelecionada()) {
                emTela = true;
                linhaTela = PainelTela::Brilho;
                iniciarBloqueado = Config::atual().iniciarBloqueado;
            } else if (estado.energiaSelecionada()) sistema.abrirEnergia();
            else if (estado.conectividadeSelecionada()) {
                emConectividade = true;
                linhaRadio = 0;
            } else if (estado.armazenamentoSelecionado()) sistema.abrirArmazenamento();
            else if (estado.dataHoraSelecionada()) {
                sistema.abrirDataHora();
                relogio = Relogio::abrir();
            }
            else return estado.aplicar(acao);
        } else if (acao == Acao::Cima || acao == Acao::Baixo) {
            linhaTela = PainelTela::mover(linhaTela, acao == Acao::Baixo);
        } else if (acao == Acao::Voltar || (linhaTela == PainelTela::Voltar && acao == Acao::Confirmar)) {
            Ajustes::cancelarTela();
            emTela = false;
        } else if (acao == Acao::Confirmar) {
            erroAoSalvar = !Ajustes::salvarTela(iniciarBloqueado);
            emTela = erroAoSalvar;
            return true;
        } else if (acao == Acao::Esquerda || acao == Acao::Direita) {
            const bool direita = acao == Acao::Direita;
            switch (linhaTela) {
                case PainelTela::Brilho: Ajustes::ajustar(Ajustes::brilho, direita); break;
                case PainelTela::Audio: erroPrevia = !Ajustes::ajustar(Ajustes::volume, direita); break;
                case PainelTela::Inatividade: Energia::tempo.ajustar(direita); break;
                case PainelTela::Bloqueio: iniciarBloqueado = !iniciarBloqueado; break;
                default: return false;
            }
        } else {
            return false;
        }
        erroAoSalvar = false;
        return true;
    }

    void desenharConteudo() {
        pararRolagemLista();
        auto& tela = M5Cardputer.Display;
        tela.startWrite();
        tela.fillRect(0, 21, tela.width(), tela.height() - 21, Tema::fundo);
        if (FerramentaRelogio::aberta()) FerramentaRelogio::desenhar();
        else if (TecladoFisico::aberto()) TecladoFisico::desenhar();
        else if (Gravador::aberto()) Gravador::desenhar();
        else if (Diagnostico::aberto()) Diagnostico::desenhar();
        else if (Explorador::aberto()) Explorador::desenhar();
        else if (sistema.fase() == Sistema::Fase::DataHora) desenharRelogio(relogio, erroAoSalvar);
        else if (sistema.fase() == Sistema::Fase::Bateria) desenharBateria();
        else if (emTela) desenharTela(linhaTela, iniciarBloqueado, erroAoSalvar, erroPrevia);
        else if (estado.emSobre()) desenharSobre();
        else if (estado.noSubmenu()) desenharSubmenu(estado, sistema, emConectividade, linhaRadio);
        else desenharPrincipal();
        tela.endWrite();
    }

    void atualizarStatus() {
        auto& tela = M5Cardputer.Display;
        tm horario = {};
        char hora[6] = "--:--";
        const bool horaValida = Relogio::ler(horario);
        if (horaValida) strftime(hora, sizeof(hora), "%H:%M", &horario);

        const auto bateria = Energia::lerBateria();
        const int nivel = bateria.nivel;
        const bool valido = bateria.valida();
        tela.startWrite();
        tela.fillRect(8, 2, 16, 16, Tema::fundo);
        if (Tempo::motor.temFuncaoAtiva(horaValida))
            desenharIcone(Icones::Relogio, 8, 2, Tema::destaque);
        const int centro = tela.width() / 2;
        tela.fillRect(centro - 24, 0, 48, 20, Tema::fundo);
        escrever(hora, centro, 3, 48, Tema::texto);

        const auto contorno = !valido ? Tema::secundario : Energia::indicadorVerde() ? Tema::ativo : Tema::texto;
        tela.drawRect(210, 5, 20, 10, contorno);
        tela.fillRect(230, 8, 2, 4, contorno);
        tela.fillRect(212, 7, 16, 6, Tema::fundo);
        const int carga = valido ? (16 * nivel + 50) / 100 : 0;
        if (carga > 0) tela.fillRect(212, 7, carga, 6, Energia::indicadorVerde() ? Tema::ativo : Tema::destaque);
        tela.endWrite();
    }
    bool renovarStatus(bool mudouCarga) {
        const uint32_t agora = millis();
        if (!mudouCarga && agora - ultimaConsulta < 5000) return false;
        ultimaConsulta = agora;
        return true;
    }

    void prepararTela(bool mostrarStatus) {
        auto& tela = M5Cardputer.Display;
        tela.fillScreen(Tema::fundo);
        tela.drawFastHLine(8, 20, 224, Tema::secundario);
        if (mostrarStatus) atualizarStatus();
        ultimaConsulta = millis();
    }

    // Recompõe a tela sem reiniciar a navegação nem os ajustes em edição.
    void restaurarTela() {
        prepararTela(!estado.noSubmenu());
        anterior = lerTeclado();
        desenharConteudo();
    }
}

void Menu::iniciar() {
    Energia::iniciar();
    Tempo::iniciar();
    disfarce.iniciar(millis(), Config::atual().iniciarBloqueado);
    if (disfarce.bloqueado()) {
        prepararTela(true);
        Bloqueio::iniciar();
    } else restaurarTela();
}

void Menu::atualizar() {
    Tempo::atualizar();
    const bool anteriorCarga = Energia::indicadorVerde();
    Energia::atualizarCarga();
    const bool mudouCarga = anteriorCarga != Energia::indicadorVerde();
    const auto aviso = Tempo::motor.aviso();
    if (aviso != Tempo::Nenhum) {
        TecladoFisico::fechar();
        Gravador::interromper();
        Tempo::tocarAviso();
    }
    using Bloqueio::Evento;
    const auto evento = disfarce.atualizar(millis(), M5Cardputer.BtnA.wasPressed(),
                                           M5Cardputer.Keyboard.isPressed() != 0, aviso != Tempo::Nenhum);
    switch (evento) {
        case Evento::Entrar:
            TecladoFisico::fechar();
            Gravador::interromper();
            Explorador::pararSimulacao();
            Reprodutor::pausar();
            avisoVisivel = Tempo::Nenhum;
            Energia::permitirEntrada(true);
            prepararTela(true);
            Bloqueio::iniciar();
            return;
        case Evento::Animar:
            if (renovarStatus(mudouCarga)) atualizarStatus();
            Bloqueio::atualizar(disfarce.instante());
            return;
        case Evento::Sair:
            Energia::permitirEntrada(true);
            restaurarTela();
            return;
        case Evento::Aguardar: return;
        case Evento::Menu: break;
        case Evento::Aviso: break;
    }
    if (evento == Evento::Aviso) {
        Energia::permitirEntrada(true);
        const auto acao = lerTeclado();
        if (avisoVisivel != aviso) {
            Explorador::pararSimulacao();
            Reprodutor::pausar();
            avisoVisivel = aviso;
            inicioAviso = millis();
            prepararTela(false);
            FerramentaRelogio::desenharAviso();
        } else if ((acao != anterior && (acao == Acao::Confirmar || acao == Acao::Voltar)) ||
                   (aviso == Tempo::FimFoco && millis() - inicioAviso >= 5000)) {
            Tempo::dispensar(acao == Acao::Confirmar);
            avisoVisivel = Tempo::Nenhum;
            if (Tempo::motor.aviso() == Tempo::Nenhum) {
                if (disfarce.bloqueado()) {
                    prepararTela(true);
                    Bloqueio::iniciar(disfarce.instante());
                } else restaurarTela();
            }
        }
        anterior = acao;
        return;
    }
    if (sistema.fase() == Sistema::Fase::Ocupado) {
        const auto fim = Config::resultado();
        if (fim == Config::Resultado::Importado) ESP.restart();
        if (fim != Config::Resultado::Pendente) {
            sistema.concluir(fim == Config::Resultado::Salvo, Config::mensagem(fim));
            anterior = lerTeclado();
            desenharConteudo();
        }
        return;
    }
    if (!Energia::permitirEntrada(TecladoFisico::aberto() || Gravador::monitorando() || Explorador::simulando() || Reprodutor::tocando())) return;
    FerramentaRelogio::atualizar();
    if (Gravador::atualizar() || Diagnostico::verificar() || Explorador::verificar()) desenharConteudo();
    if (TecladoFisico::aberto()) {
        anterior = lerTeclado();
        if (TecladoFisico::atualizar()) desenharConteudo();
        return;
    }
    if (Explorador::editando()) {
        anterior = lerTeclado();
        if (Explorador::editar()) desenharConteudo();
        return;
    }
    const Acao acao = lerTeclado();
    const bool estavaNoSubmenu = estado.noSubmenu();
    const bool estavaNoRelogio = FerramentaRelogio::aberta();
    if (acao != anterior && tratarAcao(acao)) {
        if (estavaNoRelogio && !FerramentaRelogio::aberta()) {
            restaurarTela();
            return;
        }
        if (estavaNoSubmenu && !estado.noSubmenu()) {
            auto& tela = M5Cardputer.Display;
            tela.fillRect(0, 0, tela.width(), 20, Tema::fundo);
            atualizarStatus();
            ultimaConsulta = millis();
        }
        desenharConteudo();
    }
    anterior = acao;
    atualizarRolagemLista();

    const bool bateria = sistema.fase() == Sistema::Fase::Bateria;
    if (!FerramentaRelogio::aberta() && (!estado.noSubmenu() || bateria) && renovarStatus(mudouCarga)) {
        if (bateria) desenharBateria();
        else atualizarStatus();
    }
}
