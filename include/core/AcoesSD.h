#pragma once
#include "Pasta.h"

namespace Cartao {
    struct Acoes {
        enum Item { Voltar, NovaPasta, Renomear, Copiar, Mover, Colar, Excluir, Total };
        unsigned linha = 0;
        bool comItem = false;
        void abrir(bool selecionado) { linha = 0; comItem = selecionado; }
        unsigned quantidade() const { return comItem ? unsigned(Total) : 3u; }
        Item item(unsigned i) const { return !comItem && i == 2 ? Colar : Item(i); }
        Item atual() const { return item(linha); }
        static bool disponivel(Item i, bool diretorio = false, bool pendente = false) {
            if (i == Colar) return pendente;
            if (i == Copiar || i == Mover) return !diretorio;
            return true;
        }
        bool disponivel() const { return disponivel(atual()); }
        void mover(bool abaixo) {
            linha = (linha + (abaixo ? 1 : quantidade() - 1)) % quantidade();
        }
    };

    inline const char* erroNome(const char* nome, const Pasta& pasta, bool diretorio) {
        size_t n = strlen(nome);
        if (!n) return "Digite um nome";
        if (n > 255) return "Nome muito longo";
        if (nome[0] == ' ' || nome[n-1] == ' ' || nome[n-1] == '.')
            return "Verifique espaços e ponto final";
        for (const char* p = nome; *p; ++p)
            if ((unsigned char)*p < 32 || strchr("/\\:*?\"<>|", *p)) return "Caractere inválido";
        if (diretorio && (pasta.nivel >= 32 || strlen(pasta.caminho) + n + 2 > sizeof pasta.caminho))
            return "Caminho muito longo";
        return nullptr;
    }
}
