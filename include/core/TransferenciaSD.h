#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>

namespace Cartao {
    struct Transferencia {
        enum Resultado { Sucesso, Cancelada, Conflito, SemEspaco, SemOrigem, Falha, Parcial };
        char origem[520] = {};
        char nome[256] = {};
        bool mover = false;
        Resultado resultado = Falha;
        bool pendente() const { return origem[0] != 0; }
        void limpar() { origem[0] = 0; }
        bool afetada(const char* pasta, const char* item) const {
            const auto n = strlen(pasta);
            if (!pendente() || strncmp(origem, pasta, n) || origem[n] != '/') return false;
            const char* relativo = origem + n + 1;
            const auto k = strlen(item);
            return !strncmp(relativo, item, k) && (!relativo[k] || relativo[k] == '/');
        }
        bool selecionar(const char* pasta, const char* arquivo, bool recortar) {
            if (!*arquivo || strlen(arquivo) >= sizeof nome ||
                strlen(pasta) + strlen(arquivo) + 2 > sizeof origem ||
                strchr(arquivo, '/') || strchr(arquivo, 92) ||
                !strcmp(arquivo, ".") || !strcmp(arquivo, "..")) return false;
            strcpy(origem, pasta);
            strcat(origem, "/");
            strcat(origem, arquivo);
            strcpy(nome, arquivo);
            mover = recortar;
            return true;
        }

        // Um único valor arbitra Esc e a conclusão na tarefa do cartão.
        static constexpr int cancelando = -1, finalizando = 100, concluida = 101;
        std::atomic<int> progresso{0};
        void iniciar() { progresso.store(0); }
        bool avancar(int valor) {
            int anterior = progresso.load();
            return anterior >= 0 && anterior < finalizando &&
                   progresso.compare_exchange_strong(anterior, valor);
        }
        void cancelar() {
            int atual = progresso.load();
            while (atual >= 0 && atual < finalizando &&
                   !progresso.compare_exchange_weak(atual, cancelando)) {}
        }
        bool cancelou() const { return progresso.load() == cancelando; }
    };
}
