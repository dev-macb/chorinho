#include "PerfilSD.h"
#include "config/Preferencias.h"
#include <config/PerfilJson.h>
#include "Cartao.h"
#include "TarefaSD.h"
#include <Arduino.h>
#include <atomic>
#include <sys/stat.h>
#include <cerrno>
#include <cstdio>

namespace PerfilSD {
    using Config::Perfil;
    static constexpr char arquivo[] = "/sd/chorinho.json";
    static constexpr char temporario[] = "/sd/chorinho.tmp";
    static constexpr char anterior[] = "/sd/chorinho.bak";
    static std::atomic<Resultado> estado{Resultado::Pendente};

    static bool ausente(const char* caminho) {
        struct stat st;
        return stat(caminho, &st) != 0 && errno == ENOENT;
    }

    static Resultado importar() {
        FILE* f = fopen(arquivo, "rb");
        if (!f) return errno == ENOENT ? Resultado::Ausente : Resultado::FalhaSD;
        std::string texto(Config::limite + 1, 0);
        const size_t n = fread(&texto[0], 1, texto.size(), f);
        const bool ok = !ferror(f);
        fclose(f);
        if (!ok || !Cartao::presente()) return Resultado::FalhaSD;
        texto.resize(n);
        Perfil novo;
        if (!Config::ler(texto, novo)) return Resultado::Invalido;
        return Config::salvar(novo) ? Resultado::Importado : Resultado::FalhaNVS;
    }

    static Resultado exportar() {
        std::string texto;
        if (!Config::escrever(Config::atual(), texto)) return Resultado::Invalido;
        struct stat st;
        const bool existe = stat(arquivo, &st) == 0;
        if (existe ? !S_ISREG(st.st_mode) : errno != ENOENT) return Resultado::FalhaSD;
        // Nunca sobrescreve arquivos auxiliares de uma gravação interrompida.
        if (!ausente(temporario) || !ausente(anterior)) return Resultado::Recuperar;
        if (!Cartao::garantirPasta("/sd/audio")) return Resultado::FalhaAudio;
        if (!Cartao::prepararPastaTools(Cartao::Uso::Perfil)) return Resultado::FalhaTools;
        FILE* f = fopen(temporario, "wb");
        if (!f) return Resultado::FalhaSD;
        bool ok = fwrite(texto.data(), 1, texto.size(), f) == texto.size();
        if (fclose(f) != 0) ok = false;
        if (ok) {
            FILE* teste = fopen(temporario, "rb");
            std::string lido(texto.size(), 0);
            ok = teste && fread(&lido[0], 1, lido.size(), teste) == texto.size() && lido == texto;
            if (teste) fclose(teste);
        }
        if (!ok || !Cartao::presente() || (existe && rename(arquivo, anterior))) {
            remove(temporario);
            return Resultado::FalhaSD;
        }
        if (rename(temporario, arquivo)) {
            if (existe && rename(anterior, arquivo)) return Resultado::Recuperar;
            remove(temporario);
            return Resultado::FalhaSD;
        }
        if (existe && remove(anterior)) return Resultado::Recuperar;
        return Resultado::Salvo;
    }

    template<bool lerArquivo>
    static void executar(void*) {
        Resultado fim = Resultado::SemCartao;
        if (Cartao::montar(Cartao::Uso::Perfil)) {
            fim = lerArquivo ? importar() : exportar();
            Cartao::desmontar(Cartao::Uso::Perfil);
        }
        estado.store(fim);
    }

    void transferir(bool lerArquivo) {
        estado.store(Resultado::Pendente);
        const bool iniciou = lerArquivo ? Cartao::executarEmSegundoPlano<executar<true>>("perfilSD")
                                        : Cartao::executarEmSegundoPlano<executar<false>>("perfilSD");
        if (!iniciou) estado.store(Resultado::SemMemoria);
    }

    Resultado resultado() { return estado.load(); }

    const char* mensagem(Resultado r) {
        switch (r) {
            case Resultado::Salvo: return "chorinho.json salvo";
            case Resultado::Importado: return "Perfil importado";
            case Resultado::SemCartao: return "Cartão indisponível";
            case Resultado::Ausente: return "chorinho.json ausente";
            case Resultado::Invalido: return "Perfil JSON inválido";
            case Resultado::FalhaAudio: return "Verifique a pasta /audio";
            case Resultado::FalhaTools: return "Verifique a pasta /tools";
            case Resultado::FalhaNVS: return "Falha ao salvar na NVS";
            case Resultado::Recuperar: return "Verifique .tmp e .bak no SD";
            case Resultado::SemMemoria: return "Memória insuficiente";
            default: return "Falha no cartão SD";
        }
    }
}
