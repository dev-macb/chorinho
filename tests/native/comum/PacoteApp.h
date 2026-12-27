#pragma once
#include <services/apps/ApiLua.h>
#include <services/apps/MotorLua.h>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>

// Apoio às suítes que abrem um app de exemplos/apps.
namespace PacoteApp {
    // As estruturas da VM ocupam mais memória por ponteiro no host de 64 bits.
    constexpr Apps::Limites limites{(sizeof(void*) > 4 ? 96u : 64u) * 1024, 2000, 250};
    constexpr Apps::ApiLua::Cores tema{0x0882, 0xe77e, 0x8cb3, 0x3dff, 0xfd20, 0x47ec, 0xf986};

    inline uint32_t relogio() {
        using namespace std::chrono;
        return uint32_t(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
    }

    inline std::string lerArquivo(const std::string& app, const std::string& nome) {
        std::string raiz = __FILE__;
        raiz.erase(raiz.find_last_of("/\\") + 1);
        std::string texto;
        for (const auto& pasta : {std::string(), raiz + "../../../"}) {
            FILE* f = fopen((pasta + "exemplos/apps/" + app + "/" + nome).c_str(), "rb");
            if (!f) continue;
            char bloco[1024];
            for (size_t n; (n = fread(bloco, 1, sizeof bloco, f)) > 0;) texto.append(bloco, n);
            fclose(f);
            break;
        }
        return texto;
    }

    inline const char* lerModulo(const std::string& app, const char* nome, Apps::CodigoLua& codigo) {
        const auto texto = lerArquivo(app, std::string("lib/") + nome + ".lua");
        if (texto.empty() || texto.size() > Apps::limiteModulo) return "módulo indisponível";
        codigo.tamanho = texto.size();
        codigo.texto.reset(new char[codigo.tamanho]);
        memcpy(codigo.texto.get(), texto.data(), codigo.tamanho);
        return nullptr;
    }
}
