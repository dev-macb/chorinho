#include "ExecucaoApp.h"
#include "QuadroApp.h"
#include "services/apps/MotorLua.h"
#include "services/audio/Som.h"
#include "services/sistema/Entrada.h"
#include "ui/Tema.h"
#include <Arduino.h>
#include <algorithm>
#include <cstring>

namespace ExecucaoApp {
    static Apps::MotorLua motor(Apps::Limites{64 * 1024, 2000, 250});
    static const std::string* pasta;
    static const char* falha;
    static uint64_t anteriores, bloqueadas;
    static uint32_t tempoAtivo, ultimoTempo, ultimaAtualizacao;
    static bool suspenso, somPermitido;

    static uint32_t relogio() { return millis(); }
    static uint32_t tempo() { return tempoAtivo + (suspenso ? 0 : millis() - ultimoTempo); }

    static const char* nomeEspecial(uint8_t base) {
        switch (base) {
            case ';': return "cima";
            case '.': return "baixo";
            case ',': return "esquerda";
            case '/': return "direita";
            case ' ': return "espaco";
            case Entrada::Enter: return "enter";
            case Entrada::Backspace: return "apagar";
            case Entrada::Tab: return "tab";
            default: return nullptr;
        }
    }

    static bool imprimivel(Entrada::Tecla tecla) {
        return tecla.base != Entrada::Enter && tecla.base != Entrada::Backspace && tecla.base != Entrada::Tab &&
               tecla.caractere >= 32 && tecla.caractere <= 126;
    }

    static bool pressionada(const char* nome) {
        for (unsigned i = 0; i < Entrada::quantidade(); ++i) {
            const auto tecla = Entrada::tecla(i);
            if (tecla.base == '`' || (tecla.mascara & bloqueadas)) continue;
            const char* especial = nomeEspecial(tecla.base);
            if (especial && !strcmp(nome, especial)) return true;
            if (imprimivel(tecla) && !nome[1] && (uint8_t(nome[0]) == tecla.caractere || uint8_t(nome[0]) == tecla.base))
                return true;
        }
        return false;
    }

    static const char* lerModulo(const char* nome, Apps::CodigoLua& codigo) {
        return AppsSD::lerModulo(*pasta, nome, codigo);
    }

    static void imprimir(const char* texto, size_t tamanho) {
        const int espaco = Serial.availableForWrite();
        if (espaco > 0) Serial.write(reinterpret_cast<const uint8_t*>(texto), std::min(tamanho, size_t(espaco)));
    }

    static void tocarTom(unsigned frequencia, unsigned duracao) {
        if (somPermitido && !suspenso && Som::volume() && Som::iniciar())
            Som::tocarTom(Som::Canal::Apps, frequencia, duracao);
    }

    static void pararSom() { Som::parar(Som::Canal::Apps); }

    static Apps::ApiLua api{
        {Tema::fundo, Tema::texto, Tema::secundario, Tema::destaque, Tema::titulo, Tema::ativo, Tema::perigo},
        QuadroApp::desenhar, QuadroApp::larguraTexto, pressionada, tempo, lerModulo, imprimir,
        false, false, 0, tocarTom, pararSom, nullptr
    };

    static void sincronizar() { anteriores = bloqueadas = Entrada::mapa(); }

    void liberar() {
        pararSom();
        motor.fechar();
        QuadroApp::liberar();
        pasta = nullptr;
        api.salvos = nullptr;
    }

    const char* erro() { return falha ? falha : motor.erro(); }

    Resultado sair() {
        somPermitido = false;
        pararSom();
        const bool ok = motor.chamar("encerrar");
        liberar();
        return ok ? Resultado::Saiu : Resultado::Erro;
    }

    static Resultado falhar() {
        liberar();
        return Resultado::Erro;
    }

    static Resultado desenhar() {
        if (!motor.chamar("desenhar", true)) return falhar();
        return api.sair ? sair() : Resultado::Quadro;
    }

    Resultado abrir(const std::string& id, const Apps::CodigoLua& codigo, bool som, Apps::DadosSalvos& dados) {
        falha = nullptr;
        pasta = &id;
        api.sair = false;
        api.carregando = true;
        api.modulos = 0;
        api.salvos = &dados;
        somPermitido = som;
        tempoAtivo = 0;
        ultimoTempo = millis();
        suspenso = false;
        sincronizar();
        if (!QuadroApp::criar()) {
            falha = "Sem memória para o quadro";
            return falhar();
        }
        if (!motor.abrir(codigo.texto.get(), codigo.tamanho, "@principal.lua", relogio, esp_random(),
                        Apps::ApiLua::registrar, &api)) return falhar();
        if (api.sair) return sair();
        if (!motor.iniciar()) return falhar();
        api.carregando = false;
        ultimaAtualizacao = millis();
        return api.sair ? sair() : desenhar();
    }

    Resultado suspender() {
        if (suspenso) return Resultado::Ativo;
        tempoAtivo = tempo();
        suspenso = true;
        pararSom();
        sincronizar();
        if (!motor.chamar("pausar")) return falhar();
        return api.sair ? sair() : Resultado::Ativo;
    }

    Resultado retomar() {
        if (!suspenso) return Resultado::Ativo;
        suspenso = false;
        ultimoTempo = ultimaAtualizacao = millis();
        sincronizar();
        if (!motor.chamar("retomar")) return falhar();
        return api.sair ? sair() : desenhar();
    }

    Resultado atualizar() {
        if (suspenso) return retomar();
        const auto agora = millis();
        const uint64_t teclas = Entrada::mapa();
        const uint64_t novas = teclas & ~anteriores;
        anteriores = teclas;
        bloqueadas &= teclas;
        bool redesenhar = false;
        for (unsigned i = 0; i < Entrada::quantidade(); ++i) {
            const auto tecla = Entrada::tecla(i);
            if (tecla.base == '`') return sair();
        }
        for (unsigned i = 0; i < Entrada::quantidade(); ++i) {
            const auto tecla = Entrada::tecla(i);
            if (!(tecla.mascara & novas)) continue;
            const char caractere[] = {imprimivel(tecla) ? char(tecla.caractere) : char(0), 0};
            const char* nome = nomeEspecial(tecla.base);
            if (!nome && !*caractere) continue;
            if (!motor.tecla(nome ? nome : caractere, caractere)) return falhar();
            if (api.sair) return sair();
            redesenhar = true;
        }

        const auto dt = agora - ultimaAtualizacao;
        if (dt >= 34) {
            ultimaAtualizacao = agora;
            bool pediuQuadro;
            if (!motor.atualizar(std::min<uint32_t>(dt, 100) / 1000.0f, pediuQuadro)) return falhar();
            if (api.sair) return sair();
            redesenhar |= pediuQuadro;
        }
        return redesenhar ? desenhar() : Resultado::Ativo;
    }
}
