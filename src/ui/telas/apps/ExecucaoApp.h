#pragma once
#include "services/apps/AppsSD.h"
#include "services/apps/SalvosLua.h"

namespace ExecucaoApp {
    enum class Resultado { Ativo, Quadro, Saiu, Erro };

    Resultado abrir(const std::string& id, const Apps::CodigoLua& codigo, bool som, Apps::DadosSalvos& dados);
    Resultado atualizar();
    Resultado sair();
    void liberar();
    Resultado suspender();
    Resultado retomar();
    const char* erro();
}
