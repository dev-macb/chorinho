#include "TarefaSD.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace Cartao {
    static std::atomic<unsigned> tarefas{0};

    bool operando() { return tarefas.load() != 0; }

    bool Detalhe::criarTarefa(const char* nome, void (*entrada)(void*), void* contexto) {
        constexpr unsigned pilha = 10240;
        // Conta antes de criar: a tarefa pode terminar antes do retorno.
        ++tarefas;
        if (xTaskCreate(entrada, nome, pilha, contexto, 1, nullptr) == pdPASS) return true;
        --tarefas;
        return false;
    }

    void Detalhe::finalizarTarefa() {
        --tarefas;
        vTaskDelete(nullptr);
    }

    void TarefaSD::processar(void* contexto) {
        auto& tarefa = *static_cast<TarefaSD*>(contexto);
        const bool ok = tarefa.executar();
        tarefa.ciclo.publicar(ok);
    }

    bool TarefaSD::iniciar(Operacao op, bool (*funcao)(), uint32_t agora) {
        if (ocupada() || !funcao) return false;
        ciclo.iniciar(op, agora);
        executar = funcao;
        if (executarEmSegundoPlano<processar>("leituraSD", this)) return true;
        executar = nullptr;
        return false;
    }

    Situacao TarefaSD::consultar(uint32_t agora, uint32_t minimoMontagem) {
        if (!ocupada()) return Situacao::Aguardar;
        const auto resultado = ciclo.consultar(agora, minimoMontagem);
        if (resultado != Situacao::Aguardar && resultado != Situacao::Exibir) executar = nullptr;
        return resultado;
    }
}
