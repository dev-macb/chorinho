#include "PerfisIR.h"
#include "services/armazenamento/Cartao.h"
#include <cerrno>
#include <cstdio>
#include <dirent.h>

namespace PerfisIR {
    using namespace Infravermelho;
    static constexpr auto uso = Cartao::Uso::Infravermelho;
    static constexpr size_t limiteArquivo = 256 * 1024;

    const char* pasta(Aparelho aparelho) {
        switch (aparelho) {
            case Aparelho::Tv: return "/infravermelho/tv";
            case Aparelho::Som: return "/infravermelho/som";
            case Aparelho::Ar: return "/infravermelho/ar";
        }
        return "";
    }

    static std::string caminho(Aparelho aparelho) { return std::string("/sd") + pasta(aparelho); }

    static Resultado lerPasta(Aparelho aparelho, CatalogoPerfis& destino) {
        const auto diretorio = caminho(aparelho);
        if (!Cartao::garantirPasta("/sd/infravermelho") || !Cartao::garantirPasta(diretorio.c_str()))
            return Resultado::Falha;
        DIR* dir = opendir(diretorio.c_str());
        if (!dir) return Resultado::Falha;
        errno = 0;
        while (const auto* item = readdir(dir)) {
            if (item->d_type == DT_REG) destino.incluir(item->d_name);
            errno = 0;
        }
        const bool leu = errno == 0;
        if (closedir(dir) != 0 || !leu) return Resultado::Falha;
        destino.ordenar();
        return Resultado::Pronto;
    }

    static Resultado lerPerfil(Aparelho aparelho, const std::string& nome, Perfil& destino) {
        FILE* arquivo = fopen((caminho(aparelho) + '/' + nome + ".ir").c_str(), "rb");
        if (!arquivo) return Resultado::Falha;
        LeitorPerfil leitor(aparelho, destino);
        char bloco[512];
        size_t total = 0;
        for (size_t lidos; total <= limiteArquivo && (lidos = fread(bloco, 1, sizeof bloco, arquivo)) > 0; total += lidos)
            leitor.receber(bloco, lidos);
        const bool leu = !ferror(arquivo);
        if (fclose(arquivo) != 0 || !leu) return Resultado::Falha;
        if (!leitor.concluir() || total > limiteArquivo) return Resultado::Invalido;
        return destino.utilizavel() ? Resultado::Pronto : Resultado::SemComandos;
    }

    template<class Ler>
    static Resultado comCartao(Ler ler) {
        if (!Cartao::montar(uso)) return Resultado::SemCartao;
        auto resultado = ler();
        if (!Cartao::mesmoVolume(uso)) resultado = Resultado::SemCartao;
        Cartao::desmontar(uso);
        return resultado;
    }

    Resultado listar(Aparelho aparelho, CatalogoPerfis& destino) {
        destino = {};
        return comCartao([&] { return lerPasta(aparelho, destino); });
    }

    Resultado abrir(Aparelho aparelho, const std::string& nome, Perfil& destino) {
        const auto resultado = comCartao([&] { return lerPerfil(aparelho, nome, destino); });
        if (resultado != Resultado::Pronto) destino = {};
        return resultado;
    }
}
