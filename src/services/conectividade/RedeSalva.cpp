#include "RedeSalva.h"
#include <Preferences.h>

namespace RedeSalva {
    // Restaurar padrões limpa este espaço inteiro.
    static constexpr char espaco[] = "chorinho";
    static constexpr char chave[] = "rede_wifi";
    static std::string atual;

    bool ler(Wifi::RedeLembrada& destino) {
        Preferences prefs;
        if (!prefs.begin(espaco, true)) return false;
        const bool ok = prefs.isKey(chave) && prefs.getBytesLength(chave) == sizeof destino &&
                        prefs.getBytes(chave, &destino, sizeof destino) == sizeof destino;
        prefs.end();
        return ok && destino.valida();
    }

    void carregar() {
        Wifi::RedeLembrada rede;
        atual = ler(rede) ? rede.nome : "";
    }

    const std::string& nome() { return atual; }
    bool lembrada(const Wifi::Rede& rede) { return Wifi::mesmaRede(atual, rede); }

    bool salvar(const Wifi::Rede& rede, const char* senha) {
        Wifi::RedeLembrada nova;
        Preferences prefs;
        if (!nova.montar(rede, senha) || !prefs.begin(espaco, false)) return false;
        const bool ok = prefs.putBytes(chave, &nova, sizeof nova) == sizeof nova;
        prefs.end();
        if (ok) atual = rede.nome;
        return ok;
    }

    bool esquecer() {
        Preferences prefs;
        if (!prefs.begin(espaco, false)) return false;
        const bool ok = !prefs.isKey(chave) || prefs.remove(chave);
        prefs.end();
        if (ok) atual.clear();
        return ok;
    }
}
