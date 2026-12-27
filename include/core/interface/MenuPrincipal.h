#pragma once

#include "Acao.h"
#include "Navegacao.h"

namespace Menu {
    constexpr const char* nomes[] = {
        "Apps", "Módulos", "Ferramentas", "Arquivo", "Configurações"
    };
    constexpr size_t quantidade = sizeof(nomes) / sizeof(nomes[0]);

    enum class Destino {
        Nenhum, Voltar, Instalados, Gerenciar, Wifi, Bluetooth, Infravermelho, Usb,
        Gpio, Perifericos, Relogio, Reprodutor, Gravador, Diagnostico, CartaoSD, Interno,
        DataHora, Tela, Energia, Armazenamento, Conectividade, Sobre,
        EnumeracaoBle, TecladoBluetooth, BadBle, SpamBle, Transferencias, TecladoUsb, BadUsb
    };

    struct ItemMenu {
        const char* nome;
        Destino destino;
    };

    constexpr size_t maxItens = 7;
    constexpr ItemMenu itens[][maxItens] = {
        {{"Voltar", Destino::Voltar}, {"Instalados", Destino::Instalados}, {"Gerenciar", Destino::Gerenciar}},
        {{"Voltar", Destino::Voltar}, {"Wi-Fi", Destino::Wifi}, {"Bluetooth", Destino::Bluetooth},
         {"Infravermelho", Destino::Infravermelho}, {"USB", Destino::Usb}, {"GPIO / Expansão", Destino::Gpio},
         {"Periféricos externos", Destino::Perifericos}},
        {{"Voltar", Destino::Voltar}, {"Relógio", Destino::Relogio}, {"Reprodutor de áudio", Destino::Reprodutor},
         {"Gravador", Destino::Gravador}, {"Diagnóstico", Destino::Diagnostico}},
        {{"Voltar", Destino::Voltar}, {"Cartão SD", Destino::CartaoSD}, {"Interno", Destino::Interno}},
        {{"Voltar", Destino::Voltar}, {"Data e Hora", Destino::DataHora}, {"Tela e Notificação", Destino::Tela},
         {"Energia", Destino::Energia}, {"Armazenamento", Destino::Armazenamento},
         {"Conectividade", Destino::Conectividade}, {"Sobre", Destino::Sobre}}
    };
    static_assert(sizeof(itens) / sizeof(itens[0]) == quantidade, "Falta submenu");

    constexpr ItemMenu itensBluetooth[] = {
        {"Voltar", Destino::Voltar}, {"Enumerar", Destino::EnumeracaoBle}, {"Teclado", Destino::TecladoBluetooth},
        {"BadBLE", Destino::BadBle}, {"SpamBLE", Destino::SpamBle}
    };
    constexpr ItemMenu itensUsb[] = {
        {"Voltar", Destino::Voltar}, {"Transferências", Destino::Transferencias},
        {"Teclado", Destino::TecladoUsb}, {"BadUSB", Destino::BadUsb}
    };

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

        Destino submenuPai() const {
            if (navegacao.nivelAtual() != 2) return Destino::Nenhum;
            return itens[categoria()][navegacao.selecaoPai()].destino;
        }

    public:
        size_t categoria() const { return navegacao.selecaoRaiz(); }
        bool noSubmenu() const { return !navegacao.naRaiz(); }
        size_t anterior() const { return (categoria() + quantidade - 1) % quantidade; }
        size_t proxima() const { return (categoria() + 1) % quantidade; }

        bool emUsb() const { return submenuPai() == Destino::Usb; }
        bool emBluetooth() const { return submenuPai() == Destino::Bluetooth; }

        const ItemMenu& item(size_t indice) const {
            if (emUsb()) return itensUsb[indice];
            if (emBluetooth()) return itensBluetooth[indice];
            return itens[categoria()][indice];
        }

        Destino destino() const { return noSubmenu() ? item(linha()).destino : Destino::Nenhum; }
        bool wifiSelecionado() const { return destino() == Destino::Wifi; }
        bool bluetoothSelecionado() const { return destino() == Destino::Bluetooth; }
        bool enumeracaoBleSelecionada() const { return destino() == Destino::EnumeracaoBle; }
        bool tecladoBluetoothSelecionado() const { return destino() == Destino::TecladoBluetooth; }
        bool badBleSelecionado() const { return destino() == Destino::BadBle; }
        bool spamBleSelecionado() const { return destino() == Destino::SpamBle; }
        bool infravermelhoSelecionado() const { return destino() == Destino::Infravermelho; }
        bool usbSelecionado() const { return destino() == Destino::Usb; }
        bool transferenciasSelecionada() const { return destino() == Destino::Transferencias; }
        bool tecladoUsbSelecionado() const { return destino() == Destino::TecladoUsb; }
        bool badUsbSelecionado() const { return destino() == Destino::BadUsb; }
        bool relogioSelecionado() const { return destino() == Destino::Relogio; }
        bool reprodutorSelecionado() const { return destino() == Destino::Reprodutor; }
        bool gravadorSelecionado() const { return destino() == Destino::Gravador; }
        bool diagnosticoSelecionado() const { return destino() == Destino::Diagnostico; }
        bool internoSelecionado() const { return destino() == Destino::Interno; }
        bool cartaoSelecionado() const { return destino() == Destino::CartaoSD; }
        bool dataHoraSelecionada() const { return destino() == Destino::DataHora; }
        bool telaSelecionada() const { return destino() == Destino::Tela; }
        bool energiaSelecionada() const { return destino() == Destino::Energia; }
        bool armazenamentoSelecionado() const { return destino() == Destino::Armazenamento; }
        bool conectividadeSelecionada() const { return destino() == Destino::Conectividade; }
        bool sobreSelecionado() const { return destino() == Destino::Sobre; }
        bool emSobre() const { return sobre; }
        size_t linha() const { return navegacao.selecionado(); }
        size_t total() const {
            if (emBluetooth()) return sizeof(itensBluetooth) / sizeof(itensBluetooth[0]);
            if (emUsb()) return sizeof(itensUsb) / sizeof(itensUsb[0]);
            const auto& lista = itens[categoria()];
            size_t n = 0;
            while (n < sizeof(lista) / sizeof(lista[0]) && lista[n].nome) ++n;
            return n;
        }

        bool aplicar(Acao acao) {
            if (acao >= Acao::Numero1 && acao <= Acao::Numero5) {
                if (noSubmenu()) return false;
                navegacao.selecionar(int(acao) - int(Acao::Numero1));
                return navegacao.entrar(primeiraOpcao);
            }
            if (sobre) {
                if (acao != Acao::Voltar && acao != Acao::Confirmar) return false;
                sobre = false;
                return true;
            }
            if (acao == Acao::Voltar) return navegacao.voltar();
            if (acao == Acao::Confirmar) {
                if (!noSubmenu() || usbSelecionado() || bluetoothSelecionado()) return navegacao.entrar(primeiraOpcao);
                if (sobreSelecionado()) {
                    sobre = true;
                    return true;
                }
                return destino() == Destino::Voltar && navegacao.voltar();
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
