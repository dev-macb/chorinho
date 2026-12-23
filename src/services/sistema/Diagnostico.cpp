#include "Diagnostico.h"
#include "services/armazenamento/Cartao.h"
#include "services/armazenamento/TarefaSD.h"
#include "services/armazenamento/Interno.h"
#include <M5Cardputer.h>
#include <atomic>

namespace Diagnostico {
    static std::atomic<bool> ocupado{false};
    static Discos resultado;

    static void consultar(void*) {
        resultado.interno = Interno::consultar().arquivos;
        resultado.montado = Cartao::montar();
        if (resultado.montado) {
            const auto& dados = Cartao::dados();
            resultado.sd = {dados.total, dados.usado};
            resultado.raiz = Cartao::listar();
        }
        Cartao::fechar();
        ocupado.store(false);
    }

    void consultarDiscos() {
        if (ocupado.exchange(true)) return;
        resultado = {};
        if (!Cartao::executarEmSegundoPlano<consultar>("diagSD")) {
            resultado.falhaTarefa = true;
            ocupado.store(false);
        }
    }

    bool consultando() { return ocupado.load(); }
    const Discos& discos() { return resultado; }

    constexpr int canal = 1;
    static uint8_t volumeAnterior;
    static bool usandoCanal = false;

    void pararSom() {
        if (!usandoCanal) return;
        auto& som = M5Cardputer.Speaker;
        som.stop(canal);
        som.setChannelVolume(canal, volumeAnterior);
        usandoCanal = false;
    }

    bool testarSom() {
        auto& som = M5Cardputer.Speaker;
        if (!som.getVolume() || !som.isEnabled() || !som.begin()) return false;
        if (!usandoCanal) volumeAnterior = som.getChannelVolume(canal);
        usandoCanal = true;
        som.setChannelVolume(canal, 64);
        if (som.tone(880, 180, canal, true)) return true;
        pararSom();
        return false;
    }
}
