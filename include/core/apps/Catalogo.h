#pragma once
#include "ConfigApps.h"
#include "Manifesto.h"
#include <core/armazenamento/OrdemSD.h>

namespace Apps {
    constexpr size_t limiteCatalogo = 32;

    struct AppCatalogado {
        std::string pasta;
        Manifesto manifesto;
        Situacao situacao;

        const std::string& nome() const { return manifesto.nome.empty() ? pasta : manifesto.nome; }
    };

    class Catalogo {
        std::vector<AppCatalogado> itens;
        bool excedeuLimite = false;

        static bool alfabetica(const AppCatalogado& a, const AppCatalogado& b) {
            const char* x = a.nome().c_str();
            const char* y = b.nome().c_str();
            while (*x && *y) {
                const auto letraX = Cartao::letra(x);
                const auto letraY = Cartao::letra(y);
                if (letraX != letraY) return letraX < letraY;
            }
            if (*x || *y) return !*x;
            return a.pasta < b.pasta;
        }

    public:
        static bool candidato(const std::string& pasta, bool diretorio) {
            return diretorio && !pasta.empty() && pasta.front() != '.';
        }

        void incluir(const std::string& pasta, bool diretorio, const std::string* texto, bool temCodigo) {
            if (!candidato(pasta, diretorio)) return;
            for (const auto& app : itens) if (app.pasta == pasta) return;
            if (itens.size() == limiteCatalogo) {
                excedeuLimite = true;
                return;
            }
            AppCatalogado app{pasta, {}, Situacao::ManifestoAusente};
            app.situacao = lerManifesto(texto, pasta, app.manifesto);
            if (app.situacao == Situacao::Valido && !temCodigo) app.situacao = Situacao::CodigoAusente;
            auto posicao = std::lower_bound(itens.begin(), itens.end(), app, alfabetica);
            itens.insert(posicao, std::move(app));
        }

        bool excedeu() const { return excedeuLimite; }
        const std::vector<AppCatalogado>& gerenciar() const { return itens; }

        static bool oculto(const AppCatalogado& app, const ConfigApps& config) {
            return std::find(config.ocultos.begin(), config.ocultos.end(), app.pasta) != config.ocultos.end();
        }

        // Índices da lista Gerenciar, válidos até modificar o catálogo.
        std::vector<size_t> instalados(const ConfigApps& config) const {
            std::vector<size_t> indices;
            for (size_t i = 0; i < itens.size(); ++i)
                if (itens[i].situacao == Situacao::Valido && !oculto(itens[i], config)) indices.push_back(i);
            std::stable_sort(indices.begin(), indices.end(), [&](size_t a, size_t b) {
                return std::find(config.ordem.begin(), config.ordem.end(), itens[a].pasta) <
                       std::find(config.ordem.begin(), config.ordem.end(), itens[b].pasta);
            });
            return indices;
        }
    };
}
