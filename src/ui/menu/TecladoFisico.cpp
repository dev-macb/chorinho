#include "TecladoFisico.h"
#include "services/TecladoUsb.h"
#include "services/TecladoBle.h"
#include "ui/componentes/Texto.h"

namespace TecladoFisico {
    using namespace TecladoHid;
    static Sessao sessao;
    static uint32_t codigo;

    static bool bluetooth() { return sessao.modo == Modo::Bluetooth; }
    bool aberto() { return sessao.estado != Estado::Fechado; }

    static bool enviar(const Relatorio& teclas) {
        return bluetooth() ? TecladoBle::atualizarTeclas(teclas) : TecladoUsb::atualizarTeclas(teclas);
    }

    void abrir(Modo modo) {
        if (aberto()) return;
        codigo = 0;
        sessao.abrir(modo, modo == Modo::Usb || TecladoBle::abrir());
    }

    void fechar() {
        if (!aberto()) return;
        if (sessao.estado == Estado::Ativo && !enviar({}) && !bluetooth()) {
            delay(5);
            enviar({});
        }
        if (bluetooth()) TecladoBle::fechar();
        codigo = 0;
        sessao = {};
    }

    bool atualizar() {
        auto& fisico = M5Cardputer.Keyboard;
        const auto& teclas = fisico.keysState();
        if (teclas.fn && teclas.del) {
            fechar();
            return true;
        }
        const bool conectado = bluetooth() ? TecladoBle::conectado() : TecladoUsb::conectado();
        const auto pin = bluetooth() ? TecladoBle::codigo() : 0;
        const bool mudou = sessao.conectar(conectado) || codigo != pin;
        codigo = pin;
        if (sessao.ativar(fisico.isPressed(), enviar)) return true;
        if (sessao.estado != Estado::Ativo) return mudou;

        const auto atual = sessao.ler(teclas.modifiers, teclas.fn, teclas.hid_keys.data(), teclas.hid_keys.size());
        if (atual != sessao.anterior && enviar(atual)) sessao.anterior = atual;
        return mudou;
    }

    void desenhar() {
        const bool ble = bluetooth();
        const bool falha = sessao.estado == Estado::Falha;
        const bool aguardando = sessao.estado == Estado::AguardandoSoltar;
        const bool conectado = aguardando || sessao.estado == Estado::Ativo;
        using namespace Menu;
        cabecalho(ble ? "Teclado Bluetooth" : "Teclado USB");
        char pin[16];
        snprintf(pin, sizeof pin, "%06lu", (unsigned long)codigo);
        const char* espera = falha ? "Bluetooth indisponível" : codigo ? pin :
                             ble ? "Chorinho" : "Aguardando USB";
        escrever(!conectado ? espera : aguardando ? "Solte as teclas" : "Teclado ativo",
                 120, 38, 224, conectado && !aguardando ? Tema::ativo : Tema::titulo, 1.5f);
        escrever(conectado ? "Fn + setas para navegar" : falha ? "Saia e tente novamente" :
                 codigo ? "Digite o código no dispositivo" :
                 ble ? "Pareie pelo Bluetooth" : "Conecte um cabo de dados",
                 120, 74, 224, Tema::secundario);
        dica("Fn + Backspace: voltar");
    }
}
