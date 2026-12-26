#pragma once
#include "JsonApps.h"

namespace Apps {
    constexpr size_t limiteManifesto = 2048;
    constexpr int apiAtual = 1;

    enum class Situacao {
        Valido, Incompativel, ManifestoAusente, ManifestoGrande, ManifestoInvalido,
        IdDiferente, CodigoAusente
    };

    struct Manifesto {
        std::string id, nome, versao, descricao;
    };

    inline bool versaoValida(JsonString versao) {
        if (versao.isNull() || versao.size() > 15) return false;
        unsigned partes = 1;
        bool temDigito = false;
        for (size_t i = 0; i < versao.size(); ++i) {
            const char c = versao.c_str()[i];
            if (Detalhe::digito(c)) {
                temDigito = true;
            } else {
                if (c != '.' || !temDigito || ++partes > 3) return false;
                temDigito = false;
            }
        }
        return partes == 3 && temDigito;
    }

    inline Situacao lerManifesto(const std::string* texto, const std::string& pasta, Manifesto& destino) {
        destino = Manifesto{};
        if (!texto) return Situacao::ManifestoAusente;
        if (texto->size() > limiteManifesto) return Situacao::ManifestoGrande;
        JsonDocument doc;
        if (!Detalhe::SintaxeJson(*texto).ler(doc) || !doc["api"].is<int>())
            return Situacao::ManifestoInvalido;
        if (doc["api"].as<int>() != apiAtual) return Situacao::Incompativel;

        const auto obj = doc.as<JsonObjectConst>();
        const auto descricao = obj["descricao"];
        const bool temDescricao = !descricao.isUnbound();
        const auto id = obj["id"].as<JsonString>();
        const auto nome = obj["nome"].as<JsonString>();
        const auto versao = obj["versao"].as<JsonString>();
        if (obj.size() != (temDescricao ? 5u : 4u) || id.isNull() || id.size() > 24 ||
            !Detalhe::textoValido(nome, 1, 24, 48) || !versaoValida(versao) ||
            (temDescricao && !Detalhe::textoValido(descricao.as<JsonString>(), 0, 120, 240)))
            return Situacao::ManifestoInvalido;

        std::string identificador(id.c_str(), id.size());
        if (!Detalhe::idValido(identificador)) return Situacao::ManifestoInvalido;
        destino = {identificador, nome.c_str(), versao.c_str(), temDescricao ? descricao.as<const char*>() : ""};
        return identificador == pasta ? Situacao::Valido : Situacao::IdDiferente;
    }
}
