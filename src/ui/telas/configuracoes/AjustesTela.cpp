#include "AjustesTela.h"
#include "config/Preferencias.h"
#include "services/sistema/Ajustes.h"
#include "services/sistema/Energia.h"
#include "ui/telas/menu/Submenus.h"

namespace Menu {
namespace Configuracoes {
namespace AjustesTela {
    static bool ativa = false;
    static PainelTela::Item linhaTela = PainelTela::Brilho;
    static bool iniciarBloqueado = false;
    static bool erroPrevia = false;
    static bool erroAoSalvar = false;

    bool aberta() { return ativa; }
    unsigned selecao() { return linhaTela; }

    void abrir() {
        ativa = true;
        linhaTela = PainelTela::Brilho;
        iniciarBloqueado = Config::atual().iniciarBloqueado;
        erroPrevia = erroAoSalvar = false;
    }

    void desenhar(Linhas linhas) {
        desenharTela(linhaTela, iniciarBloqueado, erroAoSalvar, erroPrevia, linhas);
    }

    bool tratar(Acao acao) {
        if (!ativa) return false;
        erroPrevia = false;
        if (acao == Acao::Cima || acao == Acao::Baixo) {
            linhaTela = PainelTela::mover(linhaTela, acao == Acao::Baixo);
        } else if (acao == Acao::Voltar || (linhaTela == PainelTela::Voltar && acao == Acao::Confirmar)) {
            Ajustes::cancelarTela();
            ativa = false;
        } else if (acao == Acao::Confirmar) {
            erroAoSalvar = !Ajustes::salvarTela(iniciarBloqueado);
            ativa = erroAoSalvar;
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

}
}
}
