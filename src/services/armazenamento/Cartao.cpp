#include "Cartao.h"
#include "AcessoUsbSD.h"
#include "TransferenciaSD.h"
#include <core/armazenamento/AcoesSD.h>
#include <core/teclado/Simulacao.h>
#include <core/audio/Wav.h>
#include <core/audio/Mp3.h>
#include <SPI.h>
#include <SD.h>
#include <vfs_api.h>
#include <ff.h>
#include <diskio.h>
#include <sd_diskio.h>
#include <dirent.h>
#include <sys/stat.h>
#include <cerrno>
#include <atomic>
#include <mutex>
#include <unistd.h>

namespace Cartao {
    enum class Filtro { Todos, Scripts, Audio };
    static Filtro filtro;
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
    static std::mutex montagem;
    static std::atomic<Uso> dono{Uso::Livre};
    static constexpr int cs = 12;
    static constexpr uint32_t frequencia = 25000000;
    static uint8_t unidadeUsb = 0xff;

    static void iniciarSpi() { SPI.begin(40, 39, 14, cs); }

    namespace AcessoUsb {
        uint32_t montar() {
            std::lock_guard<std::mutex> trava(montagem);
            if (dono != Uso::Livre) return 0;
            iniciarSpi();
            unidadeUsb = sdcard_init(cs, &SPI, frequencia);
            if (unidadeUsb == 0xff) return 0;
            if (!(disk_initialize(unidadeUsb) & STA_NOINIT)) {
                const auto setores = sdcard_num_sectors(unidadeUsb);
                if (setores && sdcard_sector_size(unidadeUsb) == 512) {
                    dono = Uso::Usb;
                    return setores;
                }
            }
            sdcard_uninit(unidadeUsb);
            unidadeUsb = 0xff;
            return 0;
        }

        void desmontar() {
            std::lock_guard<std::mutex> trava(montagem);
            if (dono != Uso::Usb) return;
            sdcard_uninit(unidadeUsb);
            unidadeUsb = 0xff;
            dono = Uso::Livre;
        }

        bool ler(uint32_t lba, uint8_t* dados, unsigned setores) {
            return disk_read(unidadeUsb, dados, lba, setores) == RES_OK;
        }

        bool gravar(uint32_t lba, const uint8_t* dados, unsigned setores) {
            return disk_write(unidadeUsb, dados, lba, setores) == RES_OK;
        }

        bool sincronizar() { return disk_ioctl(unidadeUsb, CTRL_SYNC, nullptr) == RES_OK; }
    }

    const Dados& dados() { return sd; }

    static bool usoLocal(Uso uso) { return uso != Uso::Livre && uso != Uso::Usb; }
    bool montado() { return usoLocal(dono.load()); }

    bool presente() {
        return unidade.cardType() != CARD_NONE && unidade.readRAW(setor, 0);
    }

    bool mesmoVolume(Uso uso) {
        return usoLocal(uso) && dono == uso && presente() && memcmp(setorInicial, setor, sizeof setor) == 0;
    }

    bool garantirPasta(const char* caminho) {
        struct stat st;
        if (stat(caminho, &st) == 0) return S_ISDIR(st.st_mode);
        return errno == ENOENT && mkdir(caminho, 0777) == 0;
    }

    bool prepararPastaTools(Uso uso) {
        constexpr char destino[] = "/sd/tools", legado[] = "/sd/scripts";
        if (!mesmoVolume(uso)) return false;
        struct stat info{};
        if (stat(destino, &info) == 0) return S_ISDIR(info.st_mode);
        if (errno != ENOENT) return false;

        if (stat(legado, &info) == 0) {
            if (S_ISDIR(info.st_mode)) return mesmoVolume(uso) && rename(legado, destino) == 0;
        } else if (errno != ENOENT) return false;
        return mesmoVolume(uso) && garantirPasta(destino);
    }

    // Chamadas com a trava de montagem. O dono só é publicado após validar o volume.
    static void desmontarVolume() {
        unidade.end();
        dono = Uso::Livre;
    }

    static bool montarVolume(Uso uso) {
        filtro = Filtro::Todos;
        sd.pasta = Pasta{};
        iniciarSpi();
        if (!unidade.begin(cs, SPI, frequencia, "/sd", 5, false)) return false;
        if (!presente()) {
            desmontarVolume();
            return false;
        }
        memcpy(setorInicial, setor, sizeof setor);
        // Quem não mostra o espaço evita a contagem, que pode demorar.
        if (uso != Uso::Gravador && uso != Uso::Infravermelho) {
            sd.total = unidade.totalBytes();
            sd.usado = unidade.usedBytes();
            if (!sd.total || sd.usado > sd.total || !presente()) {
                desmontarVolume();
                return false;
            }
        }
        dono = uso;
        return true;
    }

    bool montar(Uso uso) {
        std::lock_guard<std::mutex> trava(montagem);
        return usoLocal(uso) && dono == Uso::Livre && montarVolume(uso);
    }

    void desmontar(Uso uso) {
        std::lock_guard<std::mutex> trava(montagem);
        if (usoLocal(uso) && dono == uso) desmontarVolume();
    }

    bool formatar() {
        std::lock_guard<std::mutex> trava(montagem);
        if (dono != Uso::Explorador || !presente() ||
            memcmp(setorInicial, setor, sizeof setor) != 0) return false;
        const bool formatado = unidade.criarVolume();
        desmontarVolume();
        return formatado && montarVolume(Uso::Explorador);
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
            if (filtro == Filtro::Audio && item->d_type == DT_REG && !Wav::aceita(nome) && !Mp3::aceita(nome)) continue;
            if (filtro == Filtro::Scripts && (item->d_type != DT_REG || !Simulacao::aceita(nome))) continue;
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

    bool montarAudio() {
        if (!montar(Uso::Explorador)) return false;
        filtro = Filtro::Audio;
        sd.pasta = Pasta::audio();
        if (listar()) return true;
        desmontar(Uso::Explorador);
        return false;
    }

    bool montarScripts() {
        if (!montar(Uso::Explorador)) return false;
        filtro = Filtro::Scripts;
        if (prepararPastaTools(Uso::Explorador) && sd.pasta.entrar("tools") && listar()) return true;
        desmontar(Uso::Explorador);
        return false;
    }

    bool listar() {
        sd.pasta.linha = 0;
        return carregar(nullptr, 0);
    }

    static bool focalizar(const Entrada& alvo) {
        // Localiza a página do nome novo sem guardar o diretório inteiro.
        auto* dir = opendir(sd.pasta.caminho);
        if (!dir) return false;
        unsigned linha = 1;
        bool achou = false;
        errno = 0;
        while (auto* item = readdir(dir)) {
            if (!strcmp(item->d_name, ".") || !strcmp(item->d_name, "..")) continue;
            if (item->d_type != DT_DIR && item->d_type != DT_REG) continue;
            Entrada entrada{};
            if (strlen(item->d_name) >= sizeof entrada.nome) break;
            strcpy(entrada.nome, item->d_name);
            entrada.diretorio = item->d_type == DT_DIR;
            const int ordem = comparar(entrada, alvo);
            if (ordem < 0) ++linha;
            if (!ordem) achou = true;
        }
        const bool ok = !errno;
        closedir(dir);
        if (!ok) return false;
        if (!achou) return listar();
        sd.pasta.linha = linha;
        return carregar(&alvo, sd.pasta.indice() - (sd.pasta.inicio() == 0), true);
    }

    bool gravarNome(const char* nome, AcaoNome acao, const char*& aviso) {
        const bool renomear = acao == AcaoNome::Renomear;
        const bool novaPasta = acao == AcaoNome::NovaPasta;
        if (!presente() || memcmp(setorInicial, setor, sizeof setor)) return false;
        if (renomear && !sd.pasta.linha) return false;
        Entrada alvo{};
        alvo.diretorio = novaPasta || (renomear && sd.atual().diretorio);
        aviso = erroNome(nome, sd.pasta, alvo.diretorio);
        if (aviso) return true;
        if (acao == AcaoNome::NovoTexto && !textoEditavel(nome)) {
            aviso = "Extensão de texto não suportada";
            return true;
        }
        if (renomear && !strcmp(nome, sd.atual().nome)) return true;
        strcpy(alvo.nome, nome);
        char destino[520], origem[520];
        snprintf(destino, sizeof destino, "%s/%s", sd.pasta.caminho, nome);
        struct stat info{};
        if (!stat(destino, &info)) {
            aviso = "Este nome já existe";
            return true;
        }
        if (errno != ENOENT) return false;
        if (renomear) {
            snprintf(origem, sizeof origem, "%s/%s", sd.pasta.caminho, sd.atual().nome);
            if (stat(origem, &info) || bool(S_ISDIR(info.st_mode)) != alvo.diretorio) return false;
        }
        int resultado;
        if (acao == AcaoNome::NovoTexto) {
            const int fd = open(destino, O_CREAT | O_EXCL | O_WRONLY, 0666);
            resultado = fd < 0 ? -1 : close(fd);
        } else {
            resultado = novaPasta ? mkdir(destino, 0777) : rename(origem, destino);
        }
        if (resultado) {
            const int erro = errno;
            if (!presente()) return false;
            aviso = erro == ENOSPC ? "Sem espaço no cartão" : "Não foi possível salvar";
            return true;
        }
        sd.usado = unidade.usedBytes();
        return focalizar(alvo);
    }

    static void prepararMovimento(Transferencia& t) {
        // Janela de cancelamento antes da operação indivisível de renomear.
        for (int i = 0; i < 25 && t.avancar(i * 4); ++i) delay(40);
    }

    bool colar(Transferencia& t) {
        if (!presente() || memcmp(setorInicial, setor, sizeof setor) || !t.pendente() ||
            erroNome(t.nome, sd.pasta, false)) return false;
        char destino[520];
        snprintf(destino, sizeof destino, "%s/%s", sd.pasta.caminho, t.nome);
        t.resultado = transferir(t, destino, sd.total - sd.usado, prepararMovimento);
        if (!presente()) return false;
        if (t.resultado == Transferencia::SemOrigem) t.limpar();
        if (t.resultado == Transferencia::Parcial) {
            sd.usado = unidade.usedBytes();
            return listar();
        }
        if (t.resultado != Transferencia::Sucesso) return true;
        t.progresso.store(Transferencia::concluida);
        Entrada alvo{};
        strcpy(alvo.nome, t.nome);
        t.limpar();
        sd.usado = unidade.usedBytes();
        return focalizar(alvo);
    }

    bool excluir(const char*& aviso) {
        aviso = nullptr;
        auto& pasta = sd.pasta;
        if (!pasta.linha || pasta.indice() >= sd.quantidade || !presente() ||
            memcmp(setorInicial, setor, sizeof setor)) return false;
        const Entrada alvo = sd.atual();
        if (!*alvo.nome || !strcmp(alvo.nome, ".") || !strcmp(alvo.nome, "..") ||
            strchr(alvo.nome, '/') || strchr(alvo.nome, 92)) return false;
        char caminho[520];
        snprintf(caminho, sizeof caminho, "%s/%s", pasta.caminho, alvo.nome);
        struct stat info{};
        if (stat(caminho, &info) || !(alvo.diretorio ? S_ISDIR(info.st_mode) : S_ISREG(info.st_mode)))
            return false;

        if (alvo.diretorio) {
            auto* dir = opendir(caminho);
            if (!dir) return false;
            bool vazia = true;
            errno = 0;
            while (auto* item = readdir(dir)) {
                if (!strcmp(item->d_name, ".") || !strcmp(item->d_name, "..")) continue;
                vazia = false;
                break;
            }
            const bool ok = !errno;
            if (closedir(dir) || !ok) return false;
            if (!vazia) {
                aviso = "A pasta não está vazia";
                return true;
            }
        }
        // rmdir também recusa pastas que receberam conteúdo após a verificação.
        if (alvo.diretorio ? rmdir(caminho) : unlink(caminho)) {
            if (!presente()) return false;
            aviso = "Não foi possível excluir";
            return true;
        }
        sd.usado = unidade.usedBytes();
        // O sucessor ocupa a mesma linha. No fim da lista, recua uma posição.
        const bool ultimo = !sd.mais && pasta.indice() + 1 == sd.quantidade;
        if (ultimo) --pasta.linha;
        if (!pasta.linha) return listar();
        const unsigned antes = pasta.indice() + unsigned(ultimo) - (pasta.inicio() == 0);
        return carregar(&alvo, antes);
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

    bool caminhoSelecionado(std::string& caminho) {
        char completo[520];
        if (!caminhoArquivo(completo)) return false;
        caminho = completo;
        return true;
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
