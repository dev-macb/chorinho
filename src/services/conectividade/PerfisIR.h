#pragma once
#include <core/conectividade/PerfilIR.h>

// Perfis de aparelhos em /infravermelho, no cartão SD. Execute em TarefaSD.
// Cada chamada monta e desmonta o cartão, e o perfil aberto permanece na memória.
namespace PerfisIR {
    enum class Resultado { Pronto, SemCartao, Falha, Invalido, SemComandos };

    // Caminho mostrado ao usuário, sem o ponto de montagem.
    const char* pasta(Infravermelho::Aparelho aparelho);
    Resultado listar(Infravermelho::Aparelho aparelho, Infravermelho::CatalogoPerfis& destino);
    Resultado abrir(Infravermelho::Aparelho aparelho, const std::string& nome, Infravermelho::Perfil& destino);
}
