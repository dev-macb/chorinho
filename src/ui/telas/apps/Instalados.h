#pragma once
#include <core/interface/Acao.h>

namespace AppsInstalados {
    void abrir();
    bool aberta();
    bool executando();
    void suspender();
    void retomar();
    bool atualizar(bool visivel);
    bool tratar(Menu::Acao acao);
    void desenhar();
}
