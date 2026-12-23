#include "Ajustes.h"
#include "Energia.h"
#include "config/Preferencias.h"
#include <M5Cardputer.h>

namespace Ajustes {
    Ajuste brilho(5, Config::brilhoInicial);
    Ajuste volume(0, Config::volumeInicial);
    constexpr int canalPrevia = 0;

    static void aplicar(const Ajuste& ajuste) {
        if (&ajuste == &volume) M5Cardputer.Speaker.setVolume(volume.intensidade());
        else M5Cardputer.Display.setBrightness(brilho.intensidade());
    }

    void iniciar() {
        brilho.carregar(Config::atual().brilho);
        volume.carregar(Config::atual().volume);
        aplicar(brilho);
        aplicar(volume);
    }

    bool ajustar(Ajuste& ajuste, bool aumentar) {
        const int anterior = ajuste.percentual();
        ajuste.ajustar(aumentar);
        if (anterior == ajuste.percentual()) return true;
        aplicar(ajuste);
        if (&ajuste != &volume) return true;
        auto& som = M5Cardputer.Speaker;
        if (!volume.percentual()) {
            som.stop(canalPrevia);
            return true;
        }
        return som.begin() && som.tone(Config::atual().tomHz, 90, canalPrevia, true);
    }

    bool salvarTela(bool iniciarBloqueado) {
        M5Cardputer.Speaker.stop(canalPrevia);
        if (!Energia::tempo.alterado() && !brilho.alterado() && !volume.alterado() &&
            iniciarBloqueado == Config::atual().iniciarBloqueado) return true;
        const bool salvou = Config::alterar([=](Config::Perfil& p) {
            p.brilho = brilho.percentual();
            p.volume = volume.percentual();
            p.iniciarBloqueado = iniciarBloqueado;
            p.inatividade = Energia::tempo.valor().segundos;
        });
        if (!salvou) return false;
        brilho.confirmar();
        volume.confirmar();
        Energia::tempo.confirmar();
        return true;
    }

    void cancelarTela() {
        M5Cardputer.Speaker.stop(canalPrevia);
        Energia::tempo.cancelar();
        brilho.cancelar();
        volume.cancelar();
        aplicar(brilho);
        aplicar(volume);
    }
}
