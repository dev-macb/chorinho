#pragma once
#include <core/interface/Acao.h>

namespace Explorador {
    bool aberto();
    void abrir();
    void abrirScripts(bool mostrarLeituras = false);
    void abrirAudio();
    void pararSimulacao();
    bool simulando();
    void abrirFormatacao();
    void abrirInterno();
    bool verificar(bool visivel = true);
    bool editando();
    bool editar();
    bool tratar(Menu::Acao acao);
    void desenhar();
}
