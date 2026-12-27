#include "ConexaoWifi.h"
#include "Conectividade.h"
#include "RedeSalva.h"
#include <WiFi.h>
#include <esp_wifi.h>

namespace ConexaoWifi {
    using Wifi::Falha;
    struct Evento {
        enum Tipo : uint8_t { Associou, RecebeuIp, Desconectou } tipo;
        uint8_t motivo;
    };

    static Wifi::Conexao conexao;
    static Wifi::Rede atual{"", 0, 0, Wifi::Autenticacao::Aberta};
    static QueueHandle_t eventos;
    static bool restaurar;
    static bool repetiu;

    // Roda na tarefa de eventos do Arduino. A fila preserva a ordem para o loop().
    static void receber(arduino_event_id_t id, arduino_event_info_t dados) {
        Evento evento{Evento::Associou, 0};
        switch (id) {
            case ARDUINO_EVENT_WIFI_STA_CONNECTED: break;
            case ARDUINO_EVENT_WIFI_STA_GOT_IP: evento.tipo = Evento::RecebeuIp; break;
            case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
                evento = {Evento::Desconectou, dados.wifi_sta_disconnected.reason};
                break;
            default: return;
        }
        xQueueSend(eventos, &evento, 0);
    }

    static bool preparar() {
        if (eventos) return true;
        eventos = xQueueCreate(16, sizeof(Evento));
        if (!eventos) return false;
        WiFi.setAutoReconnect(false);
        WiFi.onEvent(receber);
        return true;
    }

    static Falha traduzir(uint8_t motivo) {
        switch (motivo) {
            case WIFI_REASON_NO_AP_FOUND: return Falha::RedeAusente;
            case WIFI_REASON_AUTH_FAIL:
            case WIFI_REASON_MIC_FAILURE:
            case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
            case WIFI_REASON_HANDSHAKE_TIMEOUT:
                return Wifi::pedeSenha(atual.autenticacao) ? Falha::SenhaRecusada : Falha::Outra;
            default: return Falha::Outra;
        }
    }

    // Também apaga a senha da configuração do driver.
    static void soltar() { WiFi.disconnect(false, true); }

    static void aoDesconectar(uint8_t motivo) {
        if (motivo == WIFI_REASON_ASSOC_LEAVE) {
            // Durante uma tentativa, este aviso se refere à conexão anterior.
            if (conexao.estado() != Estado::Conectando) conexao.aoDesconectar(Falha::Nenhuma);
            return;
        }
        // Na primeira queda desde o boot, o SDK conecta de novo sozinho, mesmo com a reconexão desligada.
        const bool tentandoDeNovo = !repetiu;
        repetiu = true;
        if (tentandoDeNovo && conexao.estado() == Estado::Conectando) return;
        soltar();
        if (tentandoDeNovo && conexao.estado() == Estado::Encerrando) return;
        Serial.printf("Wi-Fi: desconectado (%u)\n", unsigned(motivo));
        conexao.aoDesconectar(traduzir(motivo));
    }

    void conectar(const Wifi::Rede& rede, const char* senha) {
        if (!conexao.iniciar(millis())) return;
        atual = rede;
        restaurar = !Conectividade::ativo(Conectividade::Radio::Wifi);
        bool ok = preparar() && Conectividade::configurarWifi(true);
        if (ok) {
            // begin() devolve o último estado conhecido, que pode ser a falha de uma tentativa anterior.
            const bool falhaAntiga = WiFi.status() == WL_CONNECT_FAILED;
            const auto resposta = WiFi.begin(rede.nome.c_str(), Wifi::pedeSenha(rede.autenticacao) ? senha : nullptr);
            ok = resposta != WL_CONNECT_FAILED || falhaAntiga;
        }
        if (!ok) conexao.aoDesconectar(Falha::Radio);
    }

    bool conectarLembrada(const Wifi::Rede& rede) {
        Wifi::RedeLembrada lembrada;
        if (!RedeSalva::ler(lembrada) || !Wifi::mesmaRede(lembrada.nome, rede)) return false;
        conectar(rede, lembrada.senha);
        return true;
    }

    bool lembrar() {
        if (conexao.estado() != Estado::Conectada) return false;
        wifi_config_t config = {};
        char senha[sizeof config.sta.password + 1] = {};
        const bool lida = esp_wifi_get_config(WIFI_IF_STA, &config) == ESP_OK;
        memcpy(senha, config.sta.password, sizeof config.sta.password);
        const bool ok = lida && RedeSalva::salvar(atual, senha);
        Wifi::apagar(&config, sizeof config);
        Wifi::apagar(senha, sizeof senha);
        return ok;
    }

    void desconectar() {
        if (conexao.encerrar(millis())) soltar();
    }

    void atualizar() {
        if (conexao.estado() != Estado::Parada && !Conectividade::ativo(Conectividade::Radio::Wifi)) {
            // O usuário desligou o rádio em Conectividade.
            conexao.encerrar(millis());
            conexao.aoDesconectar(Falha::Nenhuma);
            restaurar = false;
        }
        Evento evento;
        while (eventos && xQueueReceive(eventos, &evento, 0)) {
            switch (evento.tipo) {
                case Evento::Associou: conexao.aoAssociar(); break;
                case Evento::RecebeuIp: conexao.aoReceberIp(); break;
                case Evento::Desconectou: aoDesconectar(evento.motivo); break;
            }
        }
        if (conexao.atualizar(millis())) soltar();
        if (conexao.estado() == Estado::Parada && restaurar) {
            restaurar = false;
            if (!Conectividade::configurarWifi(false))
                Serial.println("Wi-Fi: falha ao desligar o rádio após a conexão");
        }
    }

    Estado estado() { return conexao.estado(); }
    Falha falha() { return conexao.falha(); }

    bool conectadaA(const Wifi::Rede& rede) {
        return conexao.estado() == Estado::Conectada && rede.nome == atual.nome &&
               rede.autenticacao == atual.autenticacao;
    }

    const std::string& nome() { return atual.nome; }
    std::string ip() { return WiFi.localIP().toString().c_str(); }
    int sinal() { return WiFi.RSSI(); }
}
