#pragma once

#include "Navegacao.h"

namespace Menu {
    enum class Acao { Nenhuma, Esquerda, Direita, Cima, Baixo, Confirmar, Voltar, Acoes, LimparTransferencia, Zerar, ReiniciarCiclo, Configurar, Numero1, Numero2, Numero3, Numero4, Numero5 };
    constexpr const char* nomes[] = {
        "Apps", "Módulos", "Ferramentas", "Arquivo", "Configurações"
    };
    constexpr size_t quantidade = sizeof(nomes) / sizeof(nomes[0]);

    constexpr size_t linhaDiagnostico = 4;
    constexpr size_t maxItens = 7;
    constexpr const char* itens[][maxItens] = {
        {"Voltar", "Instalados", "Gerenciar"},
        {"Voltar", "Wi-Fi", "Bluetooth", "Infravermelho", "USB", "GPIO / Expansão", "Periféricos externos"},
        {"Voltar", "Relógio", "Reprodutor de áudio", "Gravador", "Diagnóstico"},
        {"Voltar", "Cartão SD", "Interno"},
        {"Voltar", "Data e Hora", "Tela e Notificação", "Energia", "Armazenamento", "Conectividade", "Sobre"}
    };
    static_assert(sizeof(itens) / sizeof(itens[0]) == quantidade, "Falta submenu");

    constexpr const char* itensBluetooth[] = {"Voltar", "Enumerar", "Teclado", "BadBLE", "SpamBLE"};
    constexpr const char* itensUsb[] = {"Voltar", "Transferências", "Teclado", "BadUSB"};

    namespace PainelTela {
        enum Item { Voltar, Brilho, Audio, Inatividade, Bloqueio, Total };
        constexpr const char* nomes[] = {"Voltar", "Brilho", "Áudio", "Apagar tela após", "Iniciar na tela de bloqueio"};
        static_assert(sizeof nomes / sizeof *nomes == Total, "Opções de tela");
        inline Item mover(Item item, bool abaixo) {
            return Item((item + (abaixo ? 1 : Total - 1)) % Total);
        }
    }

    class Estado {
        Navegacao<3> navegacao;
        bool sobre = false;

    public:
        size_t categoria() const { return navegacao.selecaoRaiz(); }
        bool noSubmenu() const { return !navegacao.naRaiz(); }
        size_t anterior() const { return (categoria() + quantidade - 1) % quantidade; }
        size_t proxima() const { return (categoria() + 1) % quantidade; }

        bool emUsb() const { return navegacao.nivelAtual() == 2 && navegacao.selecaoPai() == 4; }
        bool emBluetooth() const { return navegacao.nivelAtual() == 2 && navegacao.selecaoPai() == 2; }
        bool bluetoothSelecionado() const {
            return navegacao.nivelAtual() == 1 && categoria() == 1 && linha() == 2;
        }
        bool enumeracaoBleSelecionada() const { return emBluetooth() && linha() == 1; }
        bool tecladoBluetoothSelecionado() const { return emBluetooth() && linha() == 2; }
        bool badBleSelecionado() const { return emBluetooth() && linha() == 3; }
        bool spamBleSelecionado() const { return emBluetooth() && linha() == 4; }
        bool infravermelhoSelecionado() const {
            return navegacao.nivelAtual() == 1 && categoria() == 1 && linha() == 3;
        }
        bool usbSelecionado() const {
            return navegacao.nivelAtual() == 1 && categoria() == 1 && linha() == 4;
        }
        bool transferenciasSelecionada() const { return emUsb() && linha() == 1; }
        bool tecladoUsbSelecionado() const { return emUsb() && linha() == 2; }
        bool badUsbSelecionado() const { return emUsb() && linha() == 3; }
        bool relogioSelecionado() const {
            return noSubmenu() && categoria() == 2 && linha() == 1;
        }
        bool reprodutorSelecionado() const {
            return noSubmenu() && categoria() == 2 && linha() == 2;
        }
        bool gravadorSelecionado() const {
            return noSubmenu() && categoria() == 2 && linha() == 3;
        }
        bool diagnosticoSelecionado() const {
            return noSubmenu() && categoria() == 2 && linha() == linhaDiagnostico;
        }
        bool internoSelecionado() const {
            return noSubmenu() && categoria() == 3 && linha() == 2;
        }
        bool cartaoSelecionado() const {
            return noSubmenu() && categoria() == 3 && linha() == 1;
        }
        bool dataHoraSelecionada() const {
            return noSubmenu() && categoria() == 4 && linha() == 1;
        }
        bool telaSelecionada() const {
            return noSubmenu() && categoria() == 4 && linha() == 2;
        }
        bool energiaSelecionada() const {
            return noSubmenu() && categoria() == 4 && linha() == 3;
        }
        bool armazenamentoSelecionado() const {
            return noSubmenu() && categoria() == 4 && linha() == 4;
        }
        bool conectividadeSelecionada() const {
            return noSubmenu() && categoria() == 4 && linha() == 5;
        }
        bool sobreSelecionado() const {
            return noSubmenu() && categoria() == 4 && linha() == 6;
        }
        bool emSobre() const { return sobre; }
        size_t linha() const { return navegacao.selecionado(); }
        size_t total() const {
            if (emBluetooth()) return sizeof(itensBluetooth) / sizeof(itensBluetooth[0]);
            if (emUsb()) return sizeof(itensUsb) / sizeof(itensUsb[0]);
            const auto& lista = itens[categoria()];
            size_t n = 0;
            while (n < sizeof(lista) / sizeof(lista[0]) && lista[n]) ++n;
            return n;
        }

        bool aplicar(Acao acao) {
            if (acao >= Acao::Numero1 && acao <= Acao::Numero5) {
                if (noSubmenu()) return false;
                navegacao.selecionar(int(acao) - int(Acao::Numero1));
                return navegacao.entrar();
            }
            if (sobre) {
                if (acao != Acao::Voltar && acao != Acao::Confirmar) return false;
                sobre = false;
                return true;
            }
            if (acao == Acao::Voltar) return navegacao.voltar();
            if (acao == Acao::Confirmar) {
                if (!noSubmenu() || usbSelecionado() || bluetoothSelecionado()) return navegacao.entrar();
                if (sobreSelecionado()) {
                    sobre = true;
                    return true;
                }
                return linha() == 0 && navegacao.voltar();
            }
            if (noSubmenu()) {
                if (acao != Acao::Cima && acao != Acao::Baixo) return false;
                const size_t n = total();
                navegacao.selecionar((linha() + (acao == Acao::Cima ? n - 1 : 1)) % n);
                return true;
            }
            if (acao != Acao::Esquerda && acao != Acao::Direita) return false;
            navegacao.selecionar(acao == Acao::Esquerda ? anterior() : proxima());
            return true;
        }
    };
}
