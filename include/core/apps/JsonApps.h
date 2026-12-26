#pragma once
#include <ArduinoJson.h>
#include <cstring>
#include <string>

namespace Apps {
    namespace Detalhe {
        inline bool digito(char c) { return c >= '0' && c <= '9'; }

        inline bool idValido(const std::string& id) {
            auto letraOuDigito = [](char c) { return (c >= 'a' && c <= 'z') || digito(c); };
            if (id.empty() || id.size() > 24 || !letraOuDigito(id.front()) || !letraOuDigito(id.back()))
                return false;
            for (char c : id) if (!letraOuDigito(c) && c != '-') return false;
            return true;
        }

        // Valida escalares Unicode e avança exatamente um caractere UTF-8.
        inline bool caractere(const char*& p, const char* fim, bool controles = false) {
            const unsigned primeiro = static_cast<unsigned char>(*p++);
            if (primeiro < 0x80) return controles ? primeiro != 0 : primeiro >= 0x20 && primeiro != 0x7f;
            if (primeiro < 0xc2 || primeiro > 0xf4) return false;
            const unsigned extras = primeiro < 0xe0 ? 1 : primeiro < 0xf0 ? 2 : 3;
            unsigned valor = primeiro & (0x7f >> (extras + 1));
            for (unsigned i = 0; i < extras; ++i) {
                if (p == fim || (static_cast<unsigned char>(*p) & 0xc0) != 0x80) return false;
                valor = (valor << 6) | (static_cast<unsigned char>(*p++) & 0x3f);
            }
            const unsigned minimo[] = {0, controles ? 0x80u : 0xa0u, 0x800, 0x10000};
            return valor >= minimo[extras] && valor <= 0x10ffff && (valor < 0xd800 || valor > 0xdfff);
        }

        inline bool textoValido(JsonString texto, size_t minimo, size_t maximo, size_t bytes) {
            if (texto.isNull() || texto.size() > bytes) return false;
            const char* p = texto.c_str();
            const char* fim = p + texto.size();
            size_t caracteres = 0;
            while (p != fim) if (!caractere(p, fim) || ++caracteres > maximo) return false;
            return caracteres >= minimo;
        }

        // ArduinoJson também aceita sintaxe relaxada. Confira a gramática antes de decodificar.
        class SintaxeJson {
            const std::string& fonte;
            const char* p;
            const char* fim;
            size_t chaves = 0;
            bool dados;

            char atual() const { return p == fim ? '\0' : *p; }
            void espacos() { while (atual() && std::strchr(" \r\n\t", atual())) ++p; }
            bool consumir(char c) {
                if (atual() != c) return false;
                ++p;
                return true;
            }

            bool literal(const char* esperado) {
                while (*esperado) if (!consumir(*esperado++)) return false;
                return true;
            }

            bool hexadecimal(unsigned& codigo) {
                codigo = 0;
                for (int i = 0; i < 4; ++i) {
                    const char c = atual();
                    const char minuscula = c | 0x20;
                    if (!digito(c) && (minuscula < 'a' || minuscula > 'f')) return false;
                    codigo = codigo * 16 + (digito(c) ? c - '0' : minuscula - 'a' + 10);
                    ++p;
                }
                return true;
            }

            bool escape() {
                if (!consumir('u')) {
                    if (!atual() || !std::strchr(dados ? "\"\\/bfnrt" : "\"\\/", atual())) return false;
                    ++p;
                    return true;
                }
                unsigned codigo;
                if (!hexadecimal(codigo) || !codigo) return false;
                if (!dados && (codigo < 0x20 || (codigo >= 0x7f && codigo <= 0x9f))) return false;
                if (codigo < 0xd800 || codigo > 0xdfff) return true;
                return codigo <= 0xdbff && literal("\\u") && hexadecimal(codigo) &&
                       codigo >= 0xdc00 && codigo <= 0xdfff;
            }

            bool texto() {
                if (!consumir('"')) return false;
                while (p != fim && atual() != '"') {
                    if (consumir('\\')) { if (!escape()) return false; }
                    else if (static_cast<unsigned char>(atual()) < 0x20 || !caractere(p, fim, dados)) return false;
                }
                return consumir('"');
            }

            bool digitos() {
                if (!digito(atual())) return false;
                do { ++p; } while (digito(atual()));
                return true;
            }

            bool numero() {
                consumir('-');
                if (!consumir('0') && !digitos()) return false;
                if (consumir('.') && !digitos()) return false;
                if (!consumir('e') && !consumir('E')) return true;
                if (!consumir('+')) consumir('-');
                return digitos();
            }

            bool colecao(unsigned nivel, bool objeto) {
                if (nivel > (dados ? 4u : 5u)) return false;
                ++p;
                const char fechar = objeto ? '}' : ']';
                espacos();
                if (consumir(fechar)) return true;
                do {
                    espacos();
                    if (objeto) {
                        if (!texto()) return false;
                        espacos();
                        if (!consumir(':')) return false;
                        if (nivel == 1) ++chaves;
                    }
                    if (!valor(nivel + 1)) return false;
                    espacos();
                } while (consumir(','));
                return consumir(fechar);
            }

            bool valor(unsigned nivel) {
                espacos();
                switch (atual()) {
                    case '{': return colecao(nivel, true);
                    case '[': return colecao(nivel, false);
                    case '"': return texto();
                    case 't': return literal("true");
                    case 'f': return literal("false");
                    case 'n': return literal("null");
                    default: return numero();
                }
            }

        public:
            explicit SintaxeJson(const std::string& texto, bool estado = false)
                : fonte(texto), p(texto.data()), fim(p + texto.size()), dados(estado) {}

            bool ler(JsonDocument& doc) {
                espacos();
                const bool objeto = atual() == '{';
                if ((!objeto && (!dados || atual() != '[')) || !colecao(1, objeto)) return false;
                espacos();
                return p == fim && !deserializeJson(doc, fonte, DeserializationOption::NestingLimit(5)) &&
                       (!objeto || doc.size() == chaves);
            }
        };
    }
}
