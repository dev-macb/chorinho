#pragma once
#include <core/interface/Acao.h>

namespace Explorador {
    bool aberto();
    void abrir();
    void abrirScripts();
    void abrirAudio();
    void pararSimulacao();
    bool simulando();
    void abrirFormatacao();
    void abrirInterno();
    bool verificar();
    bool editando();
    bool editar();
    bool tratar(Menu::Acao acao);
    void desenhar();
}
