#pragma once
#include <cstdint>
#include <string>
#include <utility>

namespace Explorador {
    class EditorTexto {
        std::string conteudo;
        size_t posicao = 0;
        size_t colunaAlvo = std::string::npos;
        bool alterado = false, crlf = false;

        static bool continuacao(uint8_t byte) { return (byte & 0xc0) == 0x80; }

        static bool valido(const std::string& texto) {
            for (size_t i = 0; i < texto.size();) {
                const uint8_t byte = texto[i++];
                if (byte < 0x80) {
                    if ((byte < 32 && byte != '\t' && byte != '\n' && byte != '\r') || byte == 127)
                        return false;
                    if (byte == '\r' && (i == texto.size() || texto[i] != '\n')) return false;
                    continue;
                }
                unsigned restantes;
                if (byte >= 0xc2 && byte <= 0xdf) restantes = 1;
                else if (byte >= 0xe0 && byte <= 0xef) restantes = 2;
                else if (byte >= 0xf0 && byte <= 0xf4) restantes = 3;
                else return false;
                if (texto.size() - i < restantes) return false;
                const uint8_t segundo = texto[i];
                if ((byte == 0xe0 && segundo < 0xa0) || (byte == 0xed && segundo >= 0xa0) ||
                    (byte == 0xf0 && segundo < 0x90) || (byte == 0xf4 && segundo >= 0x90))
                    return false;
                while (restantes--) if (!continuacao(texto[i++])) return false;
            }
            return true;
        }

        size_t anterior(size_t pos) const {
            if (!pos) return pos;
            --pos;
            if (pos && conteudo[pos] == '\n' && conteudo[pos - 1] == '\r') return pos - 1;
            while (pos && continuacao(conteudo[pos])) --pos;
            return pos;
        }

        void mover(size_t pos) {
            posicao = pos;
            colunaAlvo = std::string::npos;
        }

        bool inserir(const char* dados, size_t bytes) {
            if (conteudo.size() + bytes > limite) return false;
            conteudo.insert(posicao, dados, bytes);
            mover(posicao + bytes);
            alterado = true;
            return true;
        }

    public:
        enum class Leitura { Pronto, Grande, Invalido };
        static constexpr size_t limite = 8192;
        static constexpr size_t bomBytes = 3;

        Leitura abrir(std::string texto) {
            *this = {};
            if (texto.size() > limite) return Leitura::Grande;
            if (!valido(texto)) return Leitura::Invalido;
            conteudo = std::move(texto);
            const auto quebra = conteudo.find('\n');
            crlf = quebra != std::string::npos && quebra && conteudo[quebra - 1] == '\r';
            posicao = inicio();
            return Leitura::Pronto;
        }

        const std::string& texto() const { return conteudo; }
        size_t cursor() const { return posicao; }
        bool modificado() const { return alterado; }

        // Preserva o BOM no arquivo e o mantém fora da navegação.
        size_t inicio() const { return conteudo.compare(0, bomBytes, "\xef\xbb\xbf") == 0 ? bomBytes : 0; }

        size_t proximo(size_t pos) const {
            if (pos >= conteudo.size()) return pos;
            if (conteudo[pos] == '\r') return pos + 2;
            do { ++pos; } while (pos < conteudo.size() && continuacao(conteudo[pos]));
            return pos;
        }

        size_t inicioLinha(size_t pos) const {
            const auto quebra = pos ? conteudo.rfind('\n', pos - 1) : std::string::npos;
            return quebra == std::string::npos ? inicio() : quebra + 1;
        }

        size_t fimLinha(size_t pos) const {
            const auto quebra = conteudo.find('\n', pos);
            if (quebra == std::string::npos) return conteudo.size();
            return quebra && conteudo[quebra - 1] == '\r' ? quebra - 1 : quebra;
        }

        size_t coluna() const {
            size_t numero = 0;
            for (size_t i = inicioLinha(posicao); i < posicao; i = proximo(i)) ++numero;
            return numero;
        }

        size_t linha() const {
            size_t numero = 0;
            for (size_t i = inicio(); i < posicao; ++i) if (conteudo[i] == '\n') ++numero;
            return numero;
        }

        void esquerda() { if (posicao > inicio()) mover(anterior(posicao)); }
        void direita() { mover(proximo(posicao)); }

        void vertical(bool abaixo) {
            const size_t atual = inicioLinha(posicao);
            const size_t fim = fimLinha(posicao);
            if (abaixo ? fim == conteudo.size() : atual == inicio()) return;
            if (colunaAlvo == std::string::npos) colunaAlvo = coluna();
            size_t destino = abaixo ? proximo(fim) : inicioLinha(anterior(atual));
            const size_t limiteLinha = fimLinha(destino);
            for (size_t n = 0; n < colunaAlvo && destino < limiteLinha; ++n)
                destino = proximo(destino);
            posicao = destino;
        }

        bool digitar(char tecla) {
            return (tecla == '\t' || (tecla >= 32 && tecla <= 126)) && inserir(&tecla, 1);
        }
        bool novaLinha() { return crlf ? inserir("\r\n", 2) : inserir("\n", 1); }

        void apagar() {
            if (posicao <= inicio()) return;
            const size_t antes = anterior(posicao);
            conteudo.erase(antes, posicao - antes);
            mover(antes);
            alterado = true;
        }
    };
}
