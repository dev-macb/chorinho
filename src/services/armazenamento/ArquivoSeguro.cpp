#include "ArquivoSeguro.h"
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <sys/stat.h>

namespace ArquivoSeguro {
    enum class Tipo { Ausente, Regular, Erro };

    static Tipo tipo(const char* caminho) {
        struct stat st;
        if (stat(caminho, &st) != 0) return errno == ENOENT ? Tipo::Ausente : Tipo::Erro;
        return S_ISREG(st.st_mode) ? Tipo::Regular : Tipo::Erro;
    }

    Leitura ler(const std::string& base, size_t limite, std::string& texto) {
        texto.clear();
        auto caminho = base + ".json";
        auto encontrado = tipo(caminho.c_str());
        if (encontrado == Tipo::Ausente) {
            caminho = base + ".bak";
            encontrado = tipo(caminho.c_str());
        }
        if (encontrado == Tipo::Ausente) return Leitura::Ausente;
        if (encontrado != Tipo::Regular) return Leitura::Erro;
        FILE* f = fopen(caminho.c_str(), "rb");
        if (!f) return Leitura::Erro;
        texto.resize(limite + 1);
        const size_t lidos = fread(&texto[0], 1, texto.size(), f);
        const bool ok = !ferror(f);
        const bool fechou = fclose(f) == 0;
        if (!ok || !fechou || lidos > limite) {
            texto.clear();
            return ok && fechou ? Leitura::Grande : Leitura::Erro;
        }
        texto.resize(lidos);
        return Leitura::Lido;
    }

    static bool conferir(const char* caminho, const std::string& texto) {
        FILE* f = fopen(caminho, "rb");
        if (!f) return false;
        bool igual = true;
        char buffer[256];
        for (size_t i = 0; igual && i < texto.size(); ) {
            const size_t n = texto.size() - i < sizeof buffer ? texto.size() - i : sizeof buffer;
            igual = fread(buffer, 1, n, f) == n && memcmp(buffer, texto.data() + i, n) == 0;
            i += n;
        }
        igual = igual && fgetc(f) == EOF && !ferror(f);
        return fclose(f) == 0 && igual;
    }

    bool gravar(const std::string& base, const std::string& texto, bool (*presente)()) {
        const auto atual = base + ".json", anterior = base + ".bak", temporario = base + ".tmp";
        const auto tAtual = tipo(atual.c_str()), tAnterior = tipo(anterior.c_str()), tTmp = tipo(temporario.c_str());
        if (tAtual == Tipo::Erro || tAnterior == Tipo::Erro || tTmp == Tipo::Erro) return false;
        if (tTmp == Tipo::Regular && remove(temporario.c_str()) != 0) return false;

        FILE* f = fopen(temporario.c_str(), "wb");
        if (!f) return false;
        const bool escreveu = fwrite(texto.data(), 1, texto.size(), f) == texto.size();
        const bool fechou = fclose(f) == 0;
        if (!escreveu || !fechou || !conferir(temporario.c_str(), texto) || !presente()) return false;

        // Se o atual sumiu numa troca anterior, preserve o .bak até publicar o novo arquivo.
        if (tAtual == Tipo::Regular) {
            if (tAnterior == Tipo::Regular && remove(anterior.c_str()) != 0) return false;
            if (rename(atual.c_str(), anterior.c_str()) != 0) return false;
        }
        if (rename(temporario.c_str(), atual.c_str()) != 0) return false;
        if (tAtual == Tipo::Regular || tAnterior == Tipo::Regular)
            if (remove(anterior.c_str()) != 0) return false;
        return presente();
    }

    Exclusao apagar(const std::string& base) {
        bool apagou = false;
        // O .json sai por último: sem ele, um .bak esquecido voltaria a valer na leitura.
        for (const char* extensao : {".tmp", ".bak", ".json"}) {
            const auto caminho = base + extensao;
            const auto encontrado = tipo(caminho.c_str());
            if (encontrado == Tipo::Ausente) continue;
            if (encontrado == Tipo::Erro || remove(caminho.c_str()) != 0) return Exclusao::Erro;
            apagou = true;
        }
        return apagou ? Exclusao::Apagado : Exclusao::Ausente;
    }
}
