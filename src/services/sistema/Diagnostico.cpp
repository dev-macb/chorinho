#include "Diagnostico.h"
#include "services/armazenamento/Cartao.h"
#include "services/armazenamento/TarefaSD.h"
#include "services/armazenamento/Interno.h"
#include "services/audio/Som.h"
#include <atomic>

namespace Diagnostico {
    static std::atomic<bool> ocupado{false};
    static Discos resultado;

    static void consultar(void*) {
        resultado.interno = Interno::consultar().arquivos;
        resultado.montado = Cartao::montar(Cartao::Uso::Diagnostico);
        if (resultado.montado) {
            const auto& dados = Cartao::dados();
            resultado.sd = {dados.total, dados.usado};
            resultado.raiz = Cartao::listar();
            Cartao::desmontar(Cartao::Uso::Diagnostico);
        }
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

    constexpr auto canal = Som::Canal::Diagnostico;
    static uint8_t volumeAnterior;
    static bool usandoCanal = false;

    void pararSom() {
        if (!usandoCanal) return;
        Som::parar(canal);
        Som::definirVolume(canal, volumeAnterior);
        usandoCanal = false;
    }

    bool testarSom() {
        if (!Som::volume() || !Som::disponivel() || !Som::iniciar()) return false;
        if (!usandoCanal) volumeAnterior = Som::volume(canal);
        usandoCanal = true;
        Som::definirVolume(canal, 64);
        if (Som::tocarTom(canal, 880, 180)) return true;
        pararSom();
        return false;
    }
}
