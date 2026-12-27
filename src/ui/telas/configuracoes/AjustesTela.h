#pragma once
#include "ui/Layout.h"
#include <core/interface/Acao.h>

namespace Menu {
namespace Configuracoes {
namespace AjustesTela {
    bool aberta();
    unsigned selecao();
    void abrir();
    bool tratar(Acao acao);
    void desenhar(Linhas linhas = {});
}
}
}
