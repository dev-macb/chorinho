#pragma once
#include <atomic>
#include <stdint.h>

namespace Cartao {
    enum class Operacao { Ler, Montar, Transferir, SalvarNome, Excluir, Formatar, SalvarEstado, SalvarConfig, SalvarTexto };
    enum class Situacao { Aguardar, Exibir, Sucesso, Falha, Cancelada };

    class CicloSD {
        Operacao tipo = Operacao::Ler;
        uint32_t inicio = 0;
        bool visivel = false, cancelada = false, sucesso = false;
        std::atomic<bool> pronta{false};

    public:
        void iniciar(Operacao op, uint32_t agora) {
            tipo = op;
            inicio = agora;
            cancelada = false;
            visivel = op == Operacao::Montar || op == Operacao::Transferir || op == Operacao::Formatar;
            pronta.store(false);
        }

        Operacao operacao() const { return tipo; }
        bool exibir() const { return visivel; }
        uint32_t decorrido(uint32_t agora) const { return agora - inicio; }

        void cancelarLeitura() {
            if (tipo == Operacao::Ler || tipo == Operacao::Montar) cancelada = true;
        }

        // Apenas a tarefa publica. A UI só consulta os dados após a aquisição.
        void publicar(bool ok) {
            sucesso = ok;
            pronta.store(true, std::memory_order_release);
        }

        Situacao consultar(uint32_t agora, uint32_t minimoMontagem) {
            const auto tempo = decorrido(agora);
            if (pronta.load(std::memory_order_acquire)) {
                if (cancelada) return Situacao::Cancelada;
                if (tipo != Operacao::Montar || tempo >= minimoMontagem)
                    return sucesso ? Situacao::Sucesso : Situacao::Falha;
            }
            if (!visivel && tempo >= 120) {
                visivel = true;
                return Situacao::Exibir;
            }
            return Situacao::Aguardar;
        }
    };
}
