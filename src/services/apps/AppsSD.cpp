#include "AppsSD.h"
#include "ApiLua.h"
#include "SalvosLua.h"
#include "services/armazenamento/ArquivoSeguro.h"
#include "services/armazenamento/Cartao.h"
#include <cerrno>
#include <cstdio>
#include <dirent.h>
#include <new>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

namespace AppsSD {
    static constexpr char raiz[] = "/sd/apps";
    enum class Arquivo { Ausente, Lido, Erro };

    static Arquivo lerArquivo(const char* caminho, size_t limite, std::string& texto) {
        struct stat st;
        if (stat(caminho, &st) != 0) return errno == ENOENT ? Arquivo::Ausente : Arquivo::Erro;
        texto.clear();
        // Um diretório com o nome de um manifesto ou configuração conta como arquivo inválido.
        if (!S_ISREG(st.st_mode)) return Arquivo::Lido;
        FILE* arquivo = fopen(caminho, "rb");
        if (!arquivo) return Arquivo::Erro;
        texto.resize(limite + 1);
        const size_t lidos = fread(&texto[0], 1, texto.size(), arquivo);
        const bool leu = !ferror(arquivo);
        const bool fechou = fclose(arquivo) == 0;
        texto.resize(lidos);
        return leu && fechou ? Arquivo::Lido : Arquivo::Erro;
    }

    static bool lerConfig(Leitura& leitura, std::string& texto) {
        auto resultado = lerArquivo("/sd/apps/config.json", Apps::limiteConfig, texto);
        if (resultado == Arquivo::Ausente) resultado = lerArquivo("/sd/apps/config.bak", Apps::limiteConfig, texto);
        if (resultado == Arquivo::Erro) return false;
        leitura.estadoConfig = Apps::lerConfig(resultado == Arquivo::Lido ? &texto : nullptr, leitura.config);
        return true;
    }

    static bool incluirApp(Apps::Catalogo& catalogo, const std::string& pasta, std::string& texto) {
        const std::string diretorio = std::string(raiz) + '/' + pasta;
        const auto manifesto = lerArquivo((diretorio + "/manifesto.json").c_str(), Apps::limiteManifesto, texto);
        if (manifesto == Arquivo::Erro) return false;

        struct stat st;
        const bool encontrado = stat((diretorio + "/principal.lua").c_str(), &st) == 0;
        if (!encontrado && errno != ENOENT) return false;
        catalogo.incluir(pasta, true, manifesto == Arquivo::Lido ? &texto : nullptr,
                         encontrado && S_ISREG(st.st_mode));
        return true;
    }

    static bool lerCatalogo(Apps::Catalogo& catalogo, std::string& texto) {
        DIR* diretorio = opendir(raiz);
        if (!diretorio) return false;

        bool ok = true;
        while (true) {
            errno = 0;
            const auto* item = readdir(diretorio);
            if (!item) {
                ok = errno == 0;
                break;
            }
            if (!Apps::Catalogo::candidato(item->d_name, item->d_type == DT_DIR)) continue;
            if (catalogo.gerenciar().size() == Apps::limiteCatalogo) {
                catalogo.incluir(item->d_name, true, nullptr, false);
                break;
            }
            if (!incluirApp(catalogo, item->d_name, texto)) {
                ok = false;
                break;
            }
        }
        return closedir(diretorio) == 0 && ok;
    }

    Estado carregar(Leitura& destino) {
        if (!Cartao::montar(Cartao::Uso::Apps)) return Estado::Indisponivel;
        return atualizar(destino);
    }

    static bool mesmoVolume() { return Cartao::mesmoVolume(Cartao::Uso::Apps); }

    Estado atualizar(Leitura& destino) {
        if (!mesmoVolume()) return Estado::Removido;
        Leitura leitura;
        std::string texto;
        const bool ok = Cartao::garantirPasta(raiz) && lerConfig(leitura, texto) && lerCatalogo(leitura.catalogo, texto);
        if (!mesmoVolume()) return Estado::Removido;
        if (!ok) return Estado::ErroLeitura;

        leitura.instalados = leitura.catalogo.instalados(leitura.config);
        destino = std::move(leitura);
        return Estado::Pronto;
    }

    bool gravarConfig(const Apps::ConfigApps& config) {
        std::string texto;
        return Apps::escreverConfig(config, texto) && mesmoVolume() &&
               ArquivoSeguro::gravar(std::string(raiz) + "/config", texto, mesmoVolume);
    }

    static Remocao percorrerPasta(const std::string& caminho, unsigned nivel, bool excluir);

    static Remocao percorrerItem(const std::string& caminho, unsigned nivel, bool pasta, bool excluir) {
        if (pasta) {
            const auto resultado = percorrerPasta(caminho, nivel, excluir);
            if (resultado != Remocao::Removido) return resultado;
            return !excluir || rmdir(caminho.c_str()) == 0 ? Remocao::Removido : Remocao::Falha;
        }
        if (!excluir) {
            struct stat info;
            return stat(caminho.c_str(), &info) == 0 && S_ISREG(info.st_mode)
                ? Remocao::Removido : Remocao::Falha;
        }
        return unlink(caminho.c_str()) == 0 ? Remocao::Removido : Remocao::Falha;
    }

    static Remocao percorrerPasta(const std::string& caminho, unsigned nivel, bool excluir) {
        if (nivel > 4) return Remocao::Profundidade;
        DIR* diretorio = opendir(caminho.c_str());
        if (!diretorio) return Remocao::Falha;
        auto resultado = Remocao::Removido;
        std::string manifesto;
        bool manifestoPasta = false;
        while (resultado == Remocao::Removido) {
            errno = 0;
            const auto* item = readdir(diretorio);
            if (!item) {
                if (errno) resultado = Remocao::Falha;
                break;
            }
            const char* nome = item->d_name;
            if (!strcmp(nome, ".") || !strcmp(nome, "..")) continue;
            const bool pasta = item->d_type == DT_DIR;
            if (!*nome || strpbrk(nome, "/\\:") || (!pasta && item->d_type != DT_REG)) {
                resultado = Remocao::Falha;
                break;
            }
            if (excluir && !nivel && !strcasecmp(nome, "manifesto.json")) {
                manifesto = caminho + '/' + nome;
                manifestoPasta = pasta;
            } else resultado = percorrerItem(caminho + '/' + nome, nivel + 1, pasta, excluir);
        }
        if (closedir(diretorio) != 0) return Remocao::Falha;
        if (resultado == Remocao::Removido && !manifesto.empty()) {
            if (!mesmoVolume()) return Remocao::Falha;
            return percorrerItem(manifesto, 1, manifestoPasta, true);
        }
        return resultado;
    }

    Remocao remover(const std::string& pasta) {
        if (!Apps::Detalhe::idValido(pasta)) return Remocao::NomeInvalido;
        if (!mesmoVolume()) return Remocao::Falha;
        const std::string caminho = std::string(raiz) + '/' + pasta;
        const auto confere = percorrerPasta(caminho, 0, false);
        if (confere != Remocao::Removido) return confere;
        if (!mesmoVolume()) return Remocao::Falha;
        return percorrerItem(caminho, 0, true, true);
    }

    static const char* tamanhoCodigo(const char* caminho, size_t limite, size_t& tamanho) {
        struct stat st;
        if (stat(caminho, &st) != 0 || !S_ISREG(st.st_mode)) return "arquivo indisponível";
        if (st.st_size < 0 || size_t(st.st_size) > limite) return "arquivo acima do limite";
        tamanho = size_t(st.st_size);
        return nullptr;
    }

    static const char* lerCodigo(const char* caminho, char* texto, size_t tamanho) {
        FILE* arquivo = fopen(caminho, "rb");
        if (!arquivo) return "arquivo indisponível";
        const bool leu = fread(texto, 1, tamanho, arquivo) == tamanho && fgetc(arquivo) == EOF && !ferror(arquivo);
        const bool fechou = fclose(arquivo) == 0;
        return leu && fechou ? nullptr : "falha ao ler o arquivo";
    }

    static const char* lerFonte(const std::string& caminho, size_t limite, Apps::CodigoLua& codigo) {
        size_t tamanho;
        if (const auto* erro = tamanhoCodigo(caminho.c_str(), limite, tamanho)) return erro;
        std::unique_ptr<char[]> texto(new (std::nothrow) char[tamanho ? tamanho : 1]);
        if (!texto) return "sem memória para o código";
        if (const auto* erro = lerCodigo(caminho.c_str(), texto.get(), tamanho)) return erro;
        codigo.texto = std::move(texto);
        codigo.tamanho = tamanho;
        return nullptr;
    }

    const char* lerPrincipal(const std::string& id, Apps::CodigoLua& codigo) {
        return lerFonte(std::string(raiz) + '/' + id + "/principal.lua", 32 * 1024, codigo);
    }

    const char* lerModulo(const std::string& id, const char* nome, Apps::CodigoLua& codigo) {
        return lerFonte(std::string(raiz) + '/' + id + "/lib/" + nome + ".lua", Apps::limiteModulo, codigo);
    }

    static std::string pastaSalvos(const std::string& id) { return std::string(raiz) + '/' + id + "/salvos"; }

    void lerEstado(const std::string& id, std::string& estado) {
        ArquivoSeguro::ler(pastaSalvos(id) + "/estado", Apps::limiteSalvos, estado);
    }

    bool gravarEstado(const std::string& id, const std::string& estado) {
        const auto pasta = pastaSalvos(id);
        return estado.size() <= Apps::limiteSalvos && presente() && Cartao::garantirPasta(pasta.c_str()) &&
               ArquivoSeguro::gravar(pasta + "/estado", estado, presente);
    }

    Limpeza apagarEstado(const std::string& id) {
        if (!Apps::Detalhe::idValido(id) || !mesmoVolume()) return Limpeza::Falha;
        switch (ArquivoSeguro::apagar(pastaSalvos(id) + "/estado")) {
            case ArquivoSeguro::Exclusao::Apagado: return mesmoVolume() ? Limpeza::Apagado : Limpeza::Falha;
            case ArquivoSeguro::Exclusao::Ausente: return Limpeza::SemDados;
            case ArquivoSeguro::Exclusao::Erro: break;
        }
        return Limpeza::Falha;
    }

    bool presente() { return Cartao::presente(); }
    void fechar() { Cartao::desmontar(Cartao::Uso::Apps); }
}
