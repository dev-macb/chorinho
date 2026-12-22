#include "Menu.h"
#include "Icones.h"
#include "Tema.h"
#include <MenuPrincipal.h>
#include <M5Cardputer.h>
#include <ctime>

namespace {
    using namespace Menu;
    static_assert(sizeof(Icones::categorias) / sizeof(Icones::categorias[0]) == quantidade,
                  "Cada categoria precisa de um ícone");

    Estado estado;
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
        auto& tela = M5Cardputer.Display;
        tela.fillRect(0, 0, tela.width(), 20, Tema::fundo);
        tela.setFont(&fonts::efontJA_12_b);
        tela.setTextSize(1.25f);
        tela.setTextColor(Tema::titulo);
        tela.drawString(nomes[estado.categoria()], 8, 2);
        constexpr size_t visiveis = 4;
        const size_t atual = estado.linha();
        const size_t total = estado.total();
        const size_t inicio = atual < visiveis ? 0 : atual - visiveis + 1;
        tela.setTextSize(1.5f);
        for (size_t i = inicio; i < total && i < inicio + visiveis; ++i) {
            const int y = 23 + 24 * (i - inicio);
            if (i == atual) tela.drawRoundRect(8, y, 218, 22, 3, Tema::destaque);
            const auto corIcone = i == atual ? Tema::titulo : Tema::secundario;
            const auto& icone = Icones::simbolos[Icones::submenus[estado.categoria()][i]];
            for (int linha = 0; linha < 8; ++linha) {
                for (int x = 0; x < 8; ++x) {
                    if (icone[linha] & (0x80 >> x)) {
                        tela.fillRect(15 + 2 * x, y + 3 + 2 * linha, 2, 2, corIcone);
                    }
                }
            }
            tela.setTextColor(i == atual ? Tema::destaque : Tema::secundario);
            tela.drawString(itens[estado.categoria()][i], 39, y + 2);
        }
        if (total > visiveis) {
            tela.drawFastVLine(231, 23, 94, Tema::secundario);
            tela.fillRect(230, 23 + inicio * 94 / total, 3, visiveis * 94 / total, Tema::destaque);
        }
        if (atual != 0) escrever("Em desenvolvimento", 120, 120, 220, Tema::secundario);
    }

    void desenharConteudo() {
        auto& tela = M5Cardputer.Display;
        tela.startWrite();
        tela.fillRect(0, 21, tela.width(), tela.height() - 21, Tema::fundo);
        if (estado.noSubmenu()) desenharSubmenu();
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

        // O driver limita o percentual a 0–100 mesmo quando o ADC retorna zero.
        const int milivolts = M5Cardputer.Power.getBatteryVoltage();
        const int nivel = milivolts >= 2600 && milivolts <= 4400
            ? M5Cardputer.Power.getBatteryLevel() : -1;
        const bool valido = nivel >= 0 && nivel <= 100;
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
    auto& tela = M5Cardputer.Display;
    tela.fillScreen(Tema::fundo);
    tela.drawFastHLine(8, 20, 224, Tema::secundario);
    atualizarStatus();
    ultimaConsulta = millis();
    anterior = lerTeclado();
    desenharConteudo();
}

void Menu::atualizar() {
    const Acao acao = lerTeclado();
    const bool estavaNoSubmenu = estado.noSubmenu();
    if (acao != anterior && estado.aplicar(acao)) {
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
    if (!estado.noSubmenu() && agora - ultimaConsulta >= 5000) {
        ultimaConsulta = agora;
        atualizarStatus();
    }
}
