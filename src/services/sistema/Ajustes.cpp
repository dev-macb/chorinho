#include "Ajustes.h"
#include "Energia.h"
#include "services/audio/Som.h"
#include "config/Preferencias.h"
#include <M5Cardputer.h>

namespace Ajustes {
    Ajuste brilho(5, Config::brilhoInicial);
    Ajuste volume(0, Config::volumeInicial);

    static void aplicar(const Ajuste& ajuste) {
        if (&ajuste == &volume) Som::definirVolume(volume.intensidade());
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
        if (!volume.percentual()) {
            Som::parar(Som::Canal::Previa);
            return true;
        }
        return Som::iniciar() && Som::tocarTom(Som::Canal::Previa, Config::atual().tomHz, 90);
    }

    bool salvarTela(bool iniciarBloqueado) {
        Som::parar(Som::Canal::Previa);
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
        Som::parar(Som::Canal::Previa);
        Energia::tempo.cancelar();
        brilho.cancelar();
        volume.cancelar();
        aplicar(brilho);
        aplicar(volume);
    }
}
