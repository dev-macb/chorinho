#pragma once
#include <core/interface/Acao.h>
#include <core/sistema/Sistema.h>

namespace Menu {
namespace Configuracoes {
namespace SistemaConfiguracoes {
    const Sistema& estado();
    void abrirEnergia();
    void abrirArmazenamento();
    void abrirDataHora();
    bool tratar(Acao acao);
    void desenharDataHora();
    bool ocupada();
    bool concluirTransferencia();
}
}
}
