#pragma once
#include <core/armazenamento/OperacaoSD.h>

namespace Cartao {
    // O contexto deve permanecer válido até a publicação do resultado.
    namespace Detalhe {
        bool criarTarefa(const char* nome, void (*entrada)(void*), void* contexto);
        void finalizarTarefa();
    }

    template<void (*executar)(void*)>
    bool executarEmSegundoPlano(const char* nome, void* contexto = nullptr) {
        return Detalhe::criarTarefa(nome, [](void* dados) {
            executar(dados);
            Detalhe::finalizarTarefa();
        }, contexto);
    }

    // Indica tarefa de SD em execução, qualquer que seja o fluxo que a criou.
    bool operando();

    // Instância persistente. Só o controlador inicia e consome operações.
    class TarefaSD {
        CicloSD ciclo;
        bool (*executar)() = nullptr;
        static void processar(void* contexto);

    public:
        bool iniciar(Operacao op, bool (*funcao)(), uint32_t agora);
        bool ocupada() const { return executar != nullptr; }
        const CicloSD& estado() const { return ciclo; }
        void cancelarLeitura() { ciclo.cancelarLeitura(); }
        Situacao consultar(uint32_t agora, uint32_t minimoMontagem);
    };
}
