#pragma once
#include <cstdio>
#include <cstring>
#include <cstdint>

namespace Leitor {
    enum class Formato { Desconhecido, Texto, Jpeg, Png, Bmp };

    inline Formato formato(const char* nome) {
        auto ponto = strrchr(nome, '.');
        if (!ponto) return Formato::Desconhecido;
        char ext[12] = {};
        if (strlen(++ponto) >= sizeof ext) return Formato::Desconhecido;
        for (unsigned i = 0; ponto[i]; ++i) {
            const char c = ponto[i];
            ext[i] = c >= 'A' && c <= 'Z' ? c + 32 : c;
        }
        if (!strcmp(ext, "jpg") || !strcmp(ext, "jpeg")) return Formato::Jpeg;
        if (!strcmp(ext, "png")) return Formato::Png;
        if (!strcmp(ext, "bmp")) return Formato::Bmp;
        constexpr const char* textos[] = {
            "txt", "md", "markdown", "log", "csv", "tsv", "json", "xml", "html", "htm",
            "css", "ini", "cfg", "conf", "yaml", "yml", "toml", "c", "cpp", "h", "hpp",
            "ino", "py", "js", "ts", "lua", "sh", "sql", "svg"
        };
        for (auto tipo : textos) if (!strcmp(ext, tipo)) return Formato::Texto;
        return Formato::Desconhecido;
    }

    // O decodificador BMP reserva uma linha inteira na pilha da tarefa.
    inline bool bmpCompativel(const uint8_t* cabecalho) {
        auto campo = [&](int pos) {
            uint32_t v = 0;
            for (int i = 3; i >= 0; --i) v = (v << 8) | cabecalho[pos + i];
            return v;
        };
        const uint32_t largura = campo(18);
        const int32_t altura = static_cast<int32_t>(campo(22));
        const unsigned bits = cabecalho[28] | (cabecalho[29] << 8);
        return cabecalho[0] == 'B' && cabecalho[1] == 'M' && campo(14) >= 40 &&
               largura && largura <= 1024 && altura && altura >= -2048 && altura <= 2048 &&
               (bits == 1 || bits == 4 || bits == 8 || bits == 16 || bits == 24 || bits == 32);
    }

    constexpr unsigned linhas = 7, colunas = 37, maxPaginas = 256;
    struct Pagina {
        char texto[linhas][colunas * 4 + 1];
        unsigned usadas;
        long proxima;
        bool fim;
    };

    // Decodifica uma página sem separar os bytes de um caractere UTF-8.
    inline bool lerPagina(FILE* f, long inicio, Pagina& pagina) {
        if (fseek(f, inicio, SEEK_SET)) return false;
        memset(&pagina, 0, sizeof pagina);
        if (!inicio && fgetc(f) == 0xef && fgetc(f) == 0xbb && fgetc(f) == 0xbf) {
            inicio = 3;
        }
        if (fseek(f, inicio, SEEK_SET)) return false;
        for (auto& linha : pagina.texto) {
            unsigned pos = 0, coluna = 0;
            while (true) {
                const int c = fgetc(f);
                if (c == EOF || c == '\n') break;
                if (c == '\r') {
                    const int prox = fgetc(f);
                    if (prox != EOF && prox != '\n') ungetc(prox, f);
                    break;
                }
                const unsigned largura = c == '\t' ? 1 : c >= 0xe0 ? 2 : 1;
                if (coluna + largura > colunas) {
                    ungetc(c, f);
                    break;
                }
                if (c == '\t') {
                    const unsigned n = coluna + 2 <= colunas ? 2 : 1;
                    memset(linha + pos, ' ', n);
                    pos += n;
                    coluna += n;
                    continue;
                }
                if (c < 32 || c == 127 || (c >= 128 && c < 194) || c > 244) return false;
                linha[pos++] = char(c);
                const int restantes = c < 128 ? 0 : c < 224 ? 1 : c < 240 ? 2 : 3;
                for (int i = 0; i < restantes; ++i) {
                    const int b = fgetc(f);
                    if (b < 128 || b > 191) return false;
                    if (!i && ((c == 224 && b < 160) || (c == 237 && b >= 160) ||
                               (c == 240 && b < 144) || (c == 244 && b >= 144))) return false;
                    linha[pos++] = char(b);
                }
                coluna += largura;
            }
            if (coluna || !feof(f)) ++pagina.usadas;
            if (feof(f)) break;
        }
        pagina.proxima = ftell(f);
        pagina.fim = fgetc(f) == EOF;
        return pagina.proxima >= inicio && !ferror(f);
    }
}
