#pragma once
#include "JsonApps.h"
#include <algorithm>
#include <initializer_list>
#include <utility>
#include <vector>

namespace Apps {
    constexpr size_t limiteConfig = 4096;
    constexpr size_t limiteIds = 32;

    struct ConfigApps {
        bool som = true;
        std::vector<std::string> ordem, ocultos;
    };

    enum class EstadoConfig { Ausente, Valida, Invalida };

    inline bool alternarVisibilidade(ConfigApps& config, const std::string& id) {
        if (!Detalhe::idValido(id)) return false;
        auto posicao = std::find(config.ocultos.begin(), config.ocultos.end(), id);
        if (posicao != config.ocultos.end()) config.ocultos.erase(posicao);
        else {
            if (config.ocultos.size() >= limiteIds) return false;
            config.ocultos.push_back(id);
        }
        return true;
    }

    // Um app removido não deixa ajustes para uma instalação futura. Informa se algo mudou.
    inline bool esquecerApp(ConfigApps& config, const std::string& id) {
        bool mudou = false;
        for (auto* lista : {&config.ordem, &config.ocultos}) {
            const auto fim = std::remove(lista->begin(), lista->end(), id);
            mudou |= fim != lista->end();
            lista->erase(fim, lista->end());
        }
        return mudou;
    }

    namespace Detalhe {
        inline bool lerIds(JsonArrayConst lista, std::vector<std::string>& ids) {
            if (lista.isNull() || lista.size() > limiteIds) return false;
            for (JsonVariantConst item : lista) {
                const auto texto = item.as<JsonString>();
                if (texto.isNull() || texto.size() > 24) return false;
                const std::string id(texto.c_str(), texto.size());
                if (!idValido(id)) return false;
                if (std::find(ids.begin(), ids.end(), id) == ids.end()) ids.push_back(id);
            }
            return true;
        }

        inline bool escreverIds(JsonArray lista, const std::vector<std::string>& ids) {
            if (lista.isNull() || ids.size() > limiteIds) return false;
            for (auto item = ids.begin(); item != ids.end(); ++item) {
                if (!idValido(*item)) return false;
                if (std::find(ids.begin(), item, *item) == item && !lista.add(*item)) return false;
            }
            return true;
        }
    }

    inline EstadoConfig lerConfig(const std::string* texto, ConfigApps& destino) {
        destino = ConfigApps{};
        if (!texto) return EstadoConfig::Ausente;
        if (texto->size() > limiteConfig) return EstadoConfig::Invalida;
        JsonDocument doc;
        if (!Detalhe::SintaxeJson(*texto).ler(doc) || doc.size() != 4 ||
            !doc["versao"].is<int>() || doc["versao"].as<int>() != 1 || !doc["som"].is<bool>())
            return EstadoConfig::Invalida;

        ConfigApps config;
        if (!Detalhe::lerIds(doc["ordem"].as<JsonArrayConst>(), config.ordem) ||
            !Detalhe::lerIds(doc["ocultos"].as<JsonArrayConst>(), config.ocultos)) return EstadoConfig::Invalida;
        config.som = doc["som"].as<bool>();
        destino = std::move(config);
        return EstadoConfig::Valida;
    }

    inline bool escreverConfig(const ConfigApps& config, std::string& destino) {
        JsonDocument doc;
        doc["versao"] = 1;
        doc["som"] = config.som;
        if (!Detalhe::escreverIds(doc["ordem"].to<JsonArray>(), config.ordem) ||
            !Detalhe::escreverIds(doc["ocultos"].to<JsonArray>(), config.ocultos) || doc.overflowed()) return false;
        const size_t tamanho = measureJson(doc);
        std::string texto;
        if (tamanho > limiteConfig || serializeJson(doc, texto) != tamanho) return false;
        destino = std::move(texto);
        return true;
    }
}
