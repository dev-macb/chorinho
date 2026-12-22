#include "Cartao.h"
#include <SPI.h>
#include <SD.h>
#include <vfs_api.h>
#include <ff.h>
#include <dirent.h>
#include <sys/stat.h>
#include <cerrno>

namespace Cartao {
    // A unidade FAT é atribuída pelo driver ao montar, nunca presumida como 0.
    class UnidadeSD : public fs::SDFS {
    public:
        UnidadeSD() : SDFS(fs::FSImplPtr(new VFSImpl())) {}
        bool criarVolume() {
            if (_pdrv >= FF_VOLUMES || _pdrv > 9) return false;
            const char destino[] = {char('0' + _pdrv), ':', 0};
            static BYTE trabalho[FF_MAX_SS];
            if (f_mount(nullptr, destino, 0) != FR_OK) return false;
            return f_mkfs(destino, FM_FAT | FM_FAT32, 0, trabalho, sizeof trabalho) == FR_OK;
        }
    };
    static UnidadeSD unidade;
    static uint8_t setorInicial[512];
    static Dados sd;
    static uint8_t setor[512];

    const Dados& dados() { return sd; }

    void fechar() {
        unidade.end();
    }

    bool presente() {
        return unidade.cardType() != CARD_NONE && unidade.readRAW(setor, 0);
    }

    bool montar() {
        fechar();
        sd.pasta = Pasta{};
        constexpr int cs = 12;
        SPI.begin(40, 39, 14, cs);
        if (!unidade.begin(cs, SPI, 25000000, "/sd", 5, false) || !presente()) return false;
        memcpy(setorInicial, setor, sizeof setor);
        sd.total = unidade.totalBytes();
        sd.usado = unidade.usedBytes();
        return sd.total && sd.usado <= sd.total && presente();
    }

    bool formatar() {
        if (!presente() || memcmp(setorInicial, setor, sizeof setor) != 0) return false;
        if (!unidade.criarVolume()) return false;
        return montar();
    }

    // A referência é a borda da página anterior ou a pasta de onde voltamos.
    // Lemos todo o diretório, mas guardamos somente os vizinhos da referência.
    static bool carregar(const Entrada* referencia, unsigned anteriores, bool incluirReferencia = false) {
        auto* dir = opendir(sd.pasta.caminho);
        if (!dir) return false;
        const unsigned voltar = sd.pasta.inicio() == 0 ? 1 : 0;
        Faixa antes{sd.entradas + voltar, anteriores, 0};
        Faixa depois{sd.entradas + voltar + anteriores, porPagina - voltar - anteriores, 0};
        unsigned total = 0;
        bool ok = true;
        while (true) {
            errno = 0;
            auto* item = readdir(dir);
            if (!item) {
                ok = errno == 0;
                break;
            }
            const char* nome = item->d_name;
            if (!strcmp(nome, ".") || !strcmp(nome, "..")) continue;
            if (item->d_type != DT_REG && item->d_type != DT_DIR) continue;
            Entrada entrada{};
            if (strlen(nome) >= sizeof entrada.nome) { ok = false; break; }
            strcpy(entrada.nome, nome);
            entrada.diretorio = item->d_type == DT_DIR;
            ++total;
            const int ordem = referencia ? comparar(entrada, *referencia) : 1;
            if (ordem < 0) antes.incluir(entrada, true);
            else if (ordem > 0 || incluirReferencia)
                depois.incluir(entrada, false);
        }
        closedir(dir);
        sd.quantidade = voltar + antes.quantidade + depois.quantidade;
        sd.mais = sd.pasta.inicio() + sd.quantidade < total + 1;
        return ok && antes.quantidade == anteriores && sd.pasta.indice() < sd.quantidade && presente();
    }

    bool listar() {
        sd.pasta.linha = 0;
        return carregar(nullptr, 0);
    }

    bool mover(bool abaixo) {
        auto& p = sd.pasta;
        if (abaixo && p.indice() + 1 == sd.quantidade && !sd.mais) return true;
        if (!abaixo && !p.linha) return true;
        const auto inicio = p.inicio();
        const Entrada referencia = sd.atual();
        if (abaixo) ++p.linha;
        else --p.linha;
        if (inicio == p.inicio()) return true;
        return carregar(&referencia, abaixo ? 0 : porPagina - (p.inicio() == 0));
    }

    bool entrar() {
        return sd.pasta.entrar(sd.atual().nome) && listar();
    }

    bool subir() {
        if (!sd.pasta.nivel) return false;
        Entrada referencia{};
        referencia.diretorio = true;
        strcpy(referencia.nome, strrchr(sd.pasta.caminho, '/') + 1);
        sd.pasta.subir();
        return carregar(&referencia, sd.pasta.indice() - (sd.pasta.inicio() == 0), true);
    }

    static bool caminhoArquivo(char (&caminho)[520]) {
        const auto& item = sd.atual();
        if (!sd.pasta.linha || item.diretorio || strchr(item.nome, '/') || strchr(item.nome, 92)) return false;
        const int n = snprintf(caminho, sizeof caminho, "%s/%s", sd.pasta.caminho, item.nome);
        return n > 0 && size_t(n) < sizeof caminho;
    }

    FILE* abrirLeitura() {
        char caminho[520];
        return caminhoArquivo(caminho) ? fopen(caminho, "rb") : nullptr;
    }

    bool metadados(Metadados& arquivo) {
        char caminho[520];
        if (!caminhoArquivo(caminho)) return false;
        struct stat info = {};
        if (stat(caminho, &info) || !S_ISREG(info.st_mode)) return false;
        arquivo = {static_cast<uint32_t>(info.st_size), info.st_mtime};
        return true;
    }
}
