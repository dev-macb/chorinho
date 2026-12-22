#include "Cartao.h"
#include <SPI.h>
#include <SD.h>
#include <dirent.h>
#include <sys/stat.h>
#include <cerrno>

namespace Cartao {
    static Dados sd;
    static DIR* cursor = nullptr;
    static unsigned proximo = 0;
    static Entrada pendente;
    static uint8_t setor[512];

    const Dados& dados() { return sd; }

    static void fecharPasta() {
        if (cursor) closedir(cursor);
        cursor = nullptr;
        proximo = 0;
        pendente.nome[0] = 0;
    }

    void fechar() {
        fecharPasta();
        SD.end();
    }

    bool presente() {
        return SD.cardType() != CARD_NONE && SD.readRAW(setor, 0);
    }

    bool montar() {
        fechar();
        sd.pasta = Pasta{};
        constexpr int cs = 12;
        SPI.begin(40, 39, 14, cs);
        if (!SD.begin(cs, SPI, 25000000, "/sd", 5, false) || !presente()) return false;
        sd.total = SD.totalBytes();
        sd.usado = SD.usedBytes();
        return sd.total && sd.usado <= sd.total && presente();
    }

    // A posição zero representa Voltar. Continuamos a leitura nas páginas seguintes.
    bool listar() {
        auto& pasta = sd.pasta;
        const unsigned inicio = pasta.inicio();
        if (!cursor || inicio < proximo) {
            fecharPasta();
            cursor = opendir(pasta.caminho);
            if (!cursor) return false;
            proximo = 1;
        }
        sd.quantidade = inicio ? 0 : 1;
        sd.mais = false;
        if (pendente.nome[0]) {
            sd.entradas[sd.quantidade++] = pendente;
            pendente.nome[0] = 0;
            ++proximo;
        }
        while (true) {
            errno = 0;
            auto* item = readdir(cursor);
            if (!item) return !errno && pasta.indice() < sd.quantidade && presente();
            const char* nome = item->d_name;
            if (!strcmp(nome, ".") || !strcmp(nome, "..")) continue;
            if (item->d_type != DT_REG && item->d_type != DT_DIR) continue;
            if (proximo < inicio) { ++proximo; continue; }
            if (sd.quantidade == porPagina) {
                sd.mais = true;
                // Guarda a primeira entrada da próxima página sem manter a pasta inteira.
                if (strlen(nome) >= sizeof pendente.nome) return false;
                strcpy(pendente.nome, nome);
                pendente.diretorio = item->d_type == DT_DIR;
                break;
            }
            auto& entrada = sd.entradas[sd.quantidade++];
            if (strlen(nome) >= sizeof entrada.nome) return false;
            strcpy(entrada.nome, nome);
            entrada.diretorio = item->d_type == DT_DIR;
            ++proximo;
        }
        return true;
    }

    bool mover(bool abaixo) {
        auto& p = sd.pasta;
        const auto inicio = p.inicio();
        if (abaixo) {
            if (p.indice() + 1 == sd.quantidade && !sd.mais) return true;
            ++p.linha;
        } else if (p.linha) --p.linha;
        return inicio == p.inicio() || listar();
    }

    bool entrar() {
        if (!sd.pasta.entrar(sd.atual().nome)) return false;
        fecharPasta();
        return listar();
    }

    bool subir() {
        fecharPasta();
        return sd.pasta.subir() && listar();
    }

    bool tamanho(uint64_t& bytes) {
        char caminho[520];
        snprintf(caminho, sizeof caminho, "%s/%s", sd.pasta.caminho, sd.atual().nome);
        struct stat info = {};
        if (stat(caminho, &info) || !S_ISREG(info.st_mode)) return false;
        bytes = static_cast<uint32_t>(info.st_size);
        return true;
    }
}
