#pragma once
#include "Perfil.h"
#include <ArduinoJson.h>
#include <cstring>

namespace Config {
    // O parser de fluxo para no fechamento do objeto. Rejeita lixo após o JSON.
    struct Leitor {
        const char* cursor;
        const char* fim;
        int read() { return cursor < fim ? static_cast<unsigned char>(*cursor++) : -1; }
    };

    inline bool ler(const std::string& texto, Perfil& destino) {
        if (texto.empty() || texto.size() > limite || texto.find(char(0)) != std::string::npos) return false;
        Leitor entrada{texto.data(), texto.data() + texto.size()};
        JsonDocument doc;
        if (deserializeJson(doc, entrada, DeserializationOption::NestingLimit(5))) return false;
        while (entrada.cursor != entrada.fim)
            if (!strchr(" \r\n\t", *entrada.cursor++)) return false;
        if (!doc["versao"].is<int>() || doc["versao"].as<int>() != 1 ||
            !doc["padroes"].is<JsonObject>() || doc.size() > 3) return false;
        auto base = doc["padroes"].as<JsonObjectConst>();
        const bool temBloqueio = base["iniciarBloqueado"].is<bool>();
        if (base.size() != (temBloqueio ? 6u : 5u) || !base["brilho"].is<int>() || !base["volume"].is<int>() ||
            !base["inatividade"].is<int>() || !base["wifi"].is<bool>() || !base["ble"].is<bool>()) return false;
        Perfil p;
        p.brilho = base["brilho"];
        if (temBloqueio) p.iniciarBloqueado = base["iniciarBloqueado"];
        p.volume = base["volume"];
        p.inatividade = base["inatividade"];
        p.wifi = base["wifi"];
        p.ble = base["ble"];
        if (doc.size() == 3) {
            auto extras = doc["extras"].as<JsonObject>();
            if (extras.isNull()) return false;
            auto inteiro = [&](const char* chave, int& valor) {
                if (!extras[chave].is<JsonVariant>()) return true;
                if (!extras[chave].is<int>()) return false;
                valor = extras[chave].as<int>();
                extras.remove(chave);
                return true;
            };
            if (!inteiro("leituraMs", p.leituraMs) || !inteiro("tomHz", p.tomHz) ||
                !inteiro("passoMs", p.passoMs)) return false;
            p.extras.clear();
            serializeJson(extras, p.extras);
        }
        if (!valido(p)) return false;
        destino = p;
        return true;
    }

    inline bool escrever(const Perfil& p, std::string& texto) {
        if (!valido(p)) return false;
        JsonDocument doc;
        doc["versao"] = 1;
        auto base = doc["padroes"].to<JsonObject>();
        base["brilho"] = p.brilho;
        base["iniciarBloqueado"] = p.iniciarBloqueado;
        base["volume"] = p.volume;
        base["inatividade"] = p.inatividade;
        base["wifi"] = p.wifi;
        base["ble"] = p.ble;
        JsonDocument outros;
        if (deserializeJson(outros, p.extras) || !outros.is<JsonObject>()) return false;
        doc["extras"] = outros;
        auto extras = doc["extras"].as<JsonObject>();
        extras["leituraMs"] = p.leituraMs;
        extras["tomHz"] = p.tomHz;
        extras["passoMs"] = p.passoMs;
        if (doc.overflowed() || measureJson(doc) > limite) return false;
        texto.clear();
        return serializeJson(doc, texto) == measureJson(doc);
    }
}
