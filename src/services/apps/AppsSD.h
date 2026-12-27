#pragma once
#include <core/apps/Catalogo.h>
#include "ApiLua.h"

namespace AppsSD {
    enum class Estado { Pronto, Indisponivel, ErroLeitura, Removido };

    struct Leitura {
        Apps::Catalogo catalogo;
        Apps::ConfigApps config;
        Apps::EstadoConfig estadoConfig = Apps::EstadoConfig::Ausente;
        std::vector<size_t> instalados;
    };

    // Execute em TarefaSD. Após a montagem, a sessão continua dona do cartão até fechar().
    Estado carregar(Leitura& destino);
    Estado atualizar(Leitura& destino);
    bool gravarConfig(const Apps::ConfigApps& config);
    enum class Remocao { Removido, NomeInvalido, Profundidade, Falha };
    Remocao remover(const std::string& pasta);
    enum class Limpeza { Apagado, SemDados, Falha };
    Limpeza apagarEstado(const std::string& id);
    // Requer uma sessão montada. Retorna a razão da falha ou nullptr.
    const char* lerPrincipal(const std::string& id, Apps::CodigoLua& codigo);
    const char* lerModulo(const std::string& id, const char* nome, Apps::CodigoLua& codigo);
    void lerEstado(const std::string& id, std::string& estado);
    bool gravarEstado(const std::string& id, const std::string& estado);
    bool presente();
    void fechar();
}
