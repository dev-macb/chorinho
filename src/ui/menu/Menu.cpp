#include "Menu.h"
#include "services/Ajustes.h"
#include "services/Energia.h"
#include "services/Conectividade.h"
#include <cstdio>
#include "Icones.h"
#include "ui/Tema.h"
#include <core/MenuPrincipal.h>
#include <core/Sistema.h>
#include <M5Cardputer.h>
#include <ctime>

namespace {
    using namespace Menu;
    static_assert(sizeof(Icones::categorias) / sizeof(Icones::categorias[0]) == quantidade,
                  "Cada categoria precisa de um ícone");

    Estado estado;
    Sistema sistema;
    bool emConectividade = false;
    size_t linhaRadio = 0;
    using Conectividade::Radio;
    constexpr Radio radios[] = {Radio::Wifi, Radio::Ble};
    Ajuste* edicao = nullptr;
    bool emEnergia = false;
    bool erroPrevia = false;
    bool erroAoSalvar = false;
    Acao anterior = Acao::Nenhuma;
    uint32_t ultimaConsulta = 0;

    Acao lerTeclado() {
        auto& teclado = M5Cardputer.Keyboard;
        const auto& teclas = teclado.keysState();
        if (teclas.del || teclado.isKeyPressed('`')) return Acao::Voltar;
        if (teclas.enter) return Acao::Confirmar;
        if (teclado.isKeyPressed(',')) return Acao::Esquerda;
        if (teclado.isKeyPressed('/')) return Acao::Direita;
        if (teclado.isKeyPressed(';')) return Acao::Cima;
        if (teclado.isKeyPressed('.')) return Acao::Baixo;
        return Acao::Nenhuma;
    }

    void escrever(const char* nome, int centro, int y, int largura, uint16_t cor,
                  float tamanho = 1.0f) {
        auto& tela = M5Cardputer.Display;
        tela.setFont(&fonts::efontJA_12_b);
        tela.setTextSize(1);
        const int natural = tela.textWidth(nome);
        const float escalaX = natural * tamanho > largura ? float(largura) / natural : tamanho;
        tela.setTextSize(escalaX, tamanho);
        tela.setTextColor(cor);
        tela.drawString(nome, centro - tela.textWidth(nome) / 2, y);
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

    void desenharSubmenu() {
        const bool emSistema = sistema.fase() != Sistema::Fase::Fechado;
        constexpr const char* redes[] = {"Voltar", "Wi-Fi", "Bluetooth"};
        constexpr Icones::Simbolo iconesRede[] = {Icones::Voltar, Icones::Wifi, Icones::Bluetooth};
        constexpr const char* opcoes[] = {"Voltar", "Reiniciar", "Restaurar padrões"};
        constexpr Icones::Simbolo simbolos[] = {Icones::Voltar, Icones::Energia, Icones::Sistema};
        auto& tela = M5Cardputer.Display;
        tela.fillRect(0, 0, tela.width(), 20, Tema::fundo);
        tela.setFont(&fonts::efontJA_12_b);
        tela.setTextSize(1.25f);
        tela.setTextColor(Tema::titulo);
        tela.drawString(emConectividade ? "Conectividade" : emSistema ? "Sistema" : nomes[estado.categoria()], 8, 2);
        if (sistema.fase() == Sistema::Fase::Erro) {
            escrever("Falha ao restaurar", 120, 45, 224, Tema::titulo, 1.5f);
            escrever("Enter: voltar", 120, 94, 224, Tema::texto);
            return;
        }
        if (sistema.fase() == Sistema::Fase::Confirmacao) {
            const bool restaurar = sistema.linha() == 2;
            escrever(restaurar ? "Restaurar padrões?" : "Reiniciar agora?",
                     120, 28, 224, Tema::texto, 1.5f);
            escrever(restaurar ? "Apaga os ajustes e reinicia." : "Mantém os ajustes salvos.",
                     120, 52, 224, Tema::texto);
            const bool sim = sistema.confirma();
            tela.drawRoundRect(sim ? 124 : 8, 75, 108, 27, 4, Tema::destaque);
            escrever("Cancelar", 62, 81, 100, sim ? Tema::secundario : Tema::destaque, 1.25f);
            escrever(restaurar ? "Restaurar" : "Reiniciar", 178, 81, 100,
                     sim ? Tema::titulo : Tema::secundario, 1.25f);
            escrever("< > escolher   Enter: confirmar", 120, 114, 224, Tema::texto);
            return;
        }
        constexpr size_t visiveis = 4;
        const size_t atual = emConectividade ? linhaRadio : emSistema ? sistema.linha() : estado.linha();
        const size_t total = (emConectividade || emSistema) ? 3 : estado.total();
        const size_t inicio = atual < visiveis ? 0 : atual - visiveis + 1;
        tela.setTextSize(1.5f);
        for (size_t i = inicio; i < total && i < inicio + visiveis; ++i) {
            const int y = 23 + 24 * (i - inicio);
            if (i == atual) tela.drawRoundRect(8, y, 218, 22, 3, Tema::destaque);
            const auto corIcone = i == atual ? Tema::titulo : Tema::secundario;
            const auto simbolo = emConectividade ? iconesRede[i] : emSistema ? simbolos[i] : Icones::submenus[estado.categoria()][i];
            const auto& icone = Icones::simbolos[simbolo];
            for (int linha = 0; linha < 8; ++linha) {
                for (int x = 0; x < 8; ++x) {
                    if (icone[linha] & (0x80 >> x)) {
                        tela.fillRect(15 + 2 * x, y + 3 + 2 * linha, 2, 2, corIcone);
                    }
                }
            }
            tela.setTextColor(i == atual ? Tema::destaque : Tema::secundario);
            tela.drawString(emConectividade ? redes[i] : emSistema ? opcoes[i] : itens[estado.categoria()][i], 39, y + 2);
            if (emConectividade && i > 0) {
                const bool ligado = Conectividade::ativo(radios[i - 1]);
                tela.setTextSize(1);
                const char* status = ligado ? "Ligado" : "Desligado";
                tela.drawString(status, 218 - tela.textWidth(status), y + 5);
                tela.setTextSize(1.5f);
            }
        }
        if (total > visiveis) {
            tela.drawFastVLine(231, 23, 94, Tema::secundario);
            tela.fillRect(230, 23 + inicio * 94 / total, 3, visiveis * 94 / total, Tema::destaque);
        }
        if (emConectividade) {
            if (atual) escrever(Conectividade::aviso(radios[atual - 1]), 120, 118, 224, Tema::texto);
            return;
        }
        if (emSistema) return;
        if (estado.conectividadeSelecionada()) {
            escrever("Enter: configurar rádios", 120, 120, 220, Tema::texto);
            return;
        }
        if (estado.sistemaSelecionado()) escrever("Enter: abrir sistema", 120, 120, 220, Tema::texto);
        else if (estado.telaSelecionada()) escrever("Enter: ajustar brilho", 120, 120, 220, Tema::texto);
        else if (estado.audioSelecionado()) escrever("Enter: ajustar volume", 120, 120, 220, Tema::texto);
        else if (estado.energiaSelecionada()) escrever("Enter: bateria e tela", 120, 120, 220, Tema::texto);
        else if (estado.sobreSelecionado()) escrever("Enter: informações", 120, 120, 220, Tema::texto);
        else if (atual != 0) escrever("Em desenvolvimento", 120, 120, 220, Tema::secundario);
    }

    void desenharBateria() {
        auto& tela = M5Cardputer.Display;
        const auto bateria = Energia::lerBateria();
        char info[48] = "Bateria indisponível";
        if (bateria.valida()) {
            snprintf(info, sizeof(info), "Bateria  %d%%   %d mV", bateria.nivel, bateria.mv);
        }
        tela.fillRect(0, 23, tela.width(), 21, Tema::fundo);
        escrever(info, 120, 26, 224, Tema::texto, 1.25f);
    }

    void desenharEnergia() {
        auto& tela = M5Cardputer.Display;
        tela.fillRect(0, 0, tela.width(), 20, Tema::fundo);
        tela.setFont(&fonts::efontJA_12_b);
        tela.setTextSize(1.25f);
        tela.setTextColor(Tema::titulo);
        tela.drawString("Energia", 8, 2);
        desenharBateria();
        escrever("Apagar tela após", 120, 50, 220, Tema::texto);
        tela.drawRoundRect(38, 67, 164, 29, 4, Tema::destaque);
        escrever("<", 54, 72, 16, Tema::titulo, 1.5f);
        escrever(Energia::tempo.valor().nome, 120, 72, 110, Tema::destaque, 1.5f);
        escrever(">", 186, 72, 16, Tema::titulo, 1.5f);
        if (erroAoSalvar) escrever("Falha ao salvar", 120, 99, 224, Tema::titulo);
        escrever("Enter: salvar   Esc: cancelar", 120, 117, 224, Tema::secundario);
    }

    void desenharSobre() {
        auto& tela = M5Cardputer.Display;
        tela.fillRect(0, 0, tela.width(), 20, Tema::fundo);
        tela.setFont(&fonts::efontJA_12_b);
        tela.setTextSize(1.25f);
        tela.setTextColor(Tema::titulo);
        tela.drawString("Sobre", 8, 2);
        tela.setTextSize(1);
        tela.setTextColor(Tema::destaque);
        tela.drawString("Enter / Esc: voltar", 118, 4);

        auto linha = [&](int y, const char* nome, const char* valor) {
            tela.setTextColor(Tema::secundario);
            tela.drawString(nome, 8, y);
            tela.setTextColor(Tema::texto);
            tela.drawString(valor, 232 - tela.textWidth(valor), y);
        };
        char valor[40];
        snprintf(valor, sizeof(valor), "Chorinho %s", Tema::versao);
        linha(24, "Firmware", valor);
        linha(40, "Placa", Tema::placa);
        snprintf(valor, sizeof(valor), "%s  %u MHz", ESP.getChipModel(), unsigned(ESP.getCpuFreqMHz()));
        linha(56, "CPU", valor);
        snprintf(valor, sizeof(valor), "%u / %u KiB", unsigned(ESP.getFreeHeap() / 1024),
                 unsigned(ESP.getHeapSize() / 1024));
        linha(72, "Heap livre/total", valor);
        snprintf(valor, sizeof(valor), "%u KiB", unsigned(ESP.getMinFreeHeap() / 1024));
        linha(88, "Mínimo livre", valor);
        snprintf(valor, sizeof(valor), "%u MiB", unsigned(ESP.getFlashChipSize() / 1048576));
        linha(104, "Flash total", valor);
        escrever("RAM: heap interno", 120, 120, 220, Tema::secundario);
    }

    void desenharAjuste() {
        auto& tela = M5Cardputer.Display;
        tela.fillRect(0, 0, tela.width(), 20, Tema::fundo);
        tela.setFont(&fonts::efontJA_12_b);
        tela.setTextSize(1.25f);
        tela.setTextColor(Tema::titulo);
        const bool audio = edicao == &Ajustes::volume;
        tela.drawString(audio ? "Áudio" : "Tela", 8, 2);
        char valor[24];
        snprintf(valor, sizeof(valor), "%s  %d%%", audio ? "Volume" : "Brilho", edicao->percentual());
        escrever(valor, 120, 32, 210, Tema::texto, 1.5f);
        tela.drawRoundRect(17, 60, 206, 16, 3, Tema::secundario);
        if (edicao->percentual()) tela.fillRect(20, 63, edicao->percentual() * 2, 10, Tema::destaque);
        escrever(erroAoSalvar ? "Falha ao salvar. Tente novamente" :
                 erroPrevia ? "Prévia indisponível" : "<   Ajustar   >",
                 120, 84, 226, (erroAoSalvar || erroPrevia) ? Tema::titulo : Tema::texto);
        escrever("Enter: salvar   Esc: cancelar", 120, 112, 224, Tema::secundario);
    }

    bool tratarAcao(Acao acao) {
        if (acao == Acao::Nenhuma) return false;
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
            const auto pedido = sistema.aplicar(acao);
            if (pedido == Sistema::Pedido::Restaurar && !Ajustes::restaurarPadroes()) {
                Serial.println("Falha ao restaurar preferencias");
                sistema.falha();
            } else if (pedido != Sistema::Pedido::Nenhum) {
                ESP.restart();
            }
            return true;
        }
        erroPrevia = false;
        if (emEnergia) {
            if (acao == Acao::Voltar) {
                Energia::tempo.cancelar();
                emEnergia = false;
            } else if (acao == Acao::Confirmar) {
                erroAoSalvar = !Energia::salvar();
                emEnergia = erroAoSalvar;
                return true;
            } else if (acao == Acao::Esquerda || acao == Acao::Direita) {
                Energia::tempo.ajustar(acao == Acao::Direita);
            } else return false;
        } else if (!edicao) {
            if (acao != Acao::Confirmar) return estado.aplicar(acao);
            if (estado.telaSelecionada()) edicao = &Ajustes::brilho;
            else if (estado.audioSelecionado()) edicao = &Ajustes::volume;
            else if (estado.energiaSelecionada()) emEnergia = true;
            else if (estado.conectividadeSelecionada()) {
                emConectividade = true;
                linhaRadio = 0;
            } else if (estado.sistemaSelecionado()) sistema.abrir();
            else return estado.aplicar(acao);
        } else if (acao == Acao::Voltar) {
            Ajustes::cancelar(*edicao);
            edicao = nullptr;
        } else if (acao == Acao::Confirmar) {
            if (!Ajustes::salvar(*edicao)) {
                erroAoSalvar = true;
                return true;
            }
            edicao = nullptr;
        } else if (acao == Acao::Esquerda || acao == Acao::Direita) {
            erroPrevia = !Ajustes::ajustar(*edicao, acao == Acao::Direita);
        } else {
            return false;
        }
        erroAoSalvar = false;
        return true;
    }

    void desenharConteudo() {
        auto& tela = M5Cardputer.Display;
        tela.startWrite();
        tela.fillRect(0, 21, tela.width(), tela.height() - 21, Tema::fundo);
        if (emEnergia) desenharEnergia();
        else if (edicao) desenharAjuste();
        else if (estado.emSobre()) desenharSobre();
        else if (estado.noSubmenu()) desenharSubmenu();
        else desenharPrincipal();
        tela.endWrite();
    }

    void atualizarStatus() {
        auto& tela = M5Cardputer.Display;
        const time_t agora = time(nullptr);
        tm horario = {};
        localtime_r(&agora, &horario);
        char hora[6] = "--:--";
        if (horario.tm_year + 1900 >= 2020) strftime(hora, sizeof(hora), "%H:%M", &horario);

        const auto bateria = Energia::lerBateria();
        const int nivel = bateria.nivel;
        const bool valido = bateria.valida();
        tela.startWrite();
        const int centro = tela.width() / 2;
        tela.fillRect(centro - 24, 0, 48, 20, Tema::fundo);
        escrever(hora, centro, 3, 48, Tema::texto);

        const auto contorno = valido ? Tema::texto : Tema::secundario;
        tela.drawRect(210, 5, 20, 10, contorno);
        tela.fillRect(230, 8, 2, 4, contorno);
        tela.fillRect(212, 7, 16, 6, Tema::fundo);
        const int carga = valido ? (16 * nivel + 50) / 100 : 0;
        if (carga > 0) tela.fillRect(212, 7, carga, 6, Tema::destaque);
        tela.endWrite();
    }
}

void Menu::iniciar() {
    Energia::iniciar();
    auto& tela = M5Cardputer.Display;
    tela.fillScreen(Tema::fundo);
    tela.drawFastHLine(8, 20, 224, Tema::secundario);
    atualizarStatus();
    ultimaConsulta = millis();
    anterior = lerTeclado();
    desenharConteudo();
}

void Menu::atualizar() {
    if (!Energia::permitirEntrada()) return;
    const Acao acao = lerTeclado();
    const bool estavaNoSubmenu = estado.noSubmenu();
    if (acao != anterior && tratarAcao(acao)) {
        if (estavaNoSubmenu && !estado.noSubmenu()) {
            auto& tela = M5Cardputer.Display;
            tela.fillRect(0, 0, tela.width(), 20, Tema::fundo);
            atualizarStatus();
            ultimaConsulta = millis();
        }
        desenharConteudo();
    }
    anterior = acao;

    const uint32_t agora = millis();
    if ((!estado.noSubmenu() || emEnergia) && agora - ultimaConsulta >= 5000) {
        ultimaConsulta = agora;
        if (emEnergia) desenharBateria();
        else atualizarStatus();
    }
}
