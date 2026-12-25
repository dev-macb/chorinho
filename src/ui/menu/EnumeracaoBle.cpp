#include "EnumeracaoBle.h"
#include "services/BuscaBle.h"
#include "ui/componentes/IndicadorEspera.h"
#include "ui/componentes/Lista.h"
#include <cstdio>

namespace EnumeracaoBle {
    using namespace Menu;
    using BuscaBle::Estado;
    static bool visivel;
    static bool detalhes;
    static bool iniciando;
    static unsigned linha;
    static Estado estado;
    static IndicadorEspera indicador;

    bool aberta() { return visivel; }

    void abrir() {
        visivel = true;
        detalhes = false;
        linha = 0;
        iniciando = true;
        estado = Estado::Buscando;
    }

    void fechar() {
        if (!visivel) return;
        indicador.finalizar();
        BuscaBle::fechar();
        visivel = false;
    }

    void ocultar() { indicador.finalizar(); }

    bool atualizar(bool primeiroPlano) {
        if (!visivel || estado != Estado::Buscando) return false;
        if (primeiroPlano) indicador.atualizar();
        if (iniciando) {
            if (!primeiroPlano) return false;
            iniciando = false;
            if (!BuscaBle::iniciar()) estado = Estado::Falha;
            return estado == Estado::Falha;
        }
        estado = BuscaBle::atualizar();
        return estado != Estado::Buscando;
    }

    bool tratar(Acao acao) {
        if (acao == Acao::Voltar) {
            if (detalhes) detalhes = false;
            else fechar();
            return true;
        }
        if (estado == Estado::Buscando || detalhes) return false;
        if (acao == Acao::Confirmar) {
            if (linha) detalhes = true;
            else abrir();
            return true;
        }
        if (acao != Acao::Cima && acao != Acao::Baixo) return false;
        const unsigned total = BuscaBle::resultados().size() + 1;
        if (total == 1) return false;
        linha = (linha + (acao == Acao::Baixo ? 1 : total - 1)) % total;
        return true;
    }

    static const char* nome(const BuscaBle::Dispositivo& dispositivo) {
        return dispositivo.nome.empty() ? dispositivo.endereco.c_str() : dispositivo.nome.c_str();
    }

    static void sinal(const BuscaBle::Dispositivo& dispositivo, char (&texto)[16]) {
        if (dispositivo.temSinal()) snprintf(texto, sizeof texto, "%d dBm", dispositivo.rssi);
        else snprintf(texto, sizeof texto, "Sem RSSI");
    }

    void desenhar() {
        UI_TELA("enumeracao_ble");
        if (estado == Estado::Buscando) {
            cabecalho("Enumeração BLE");
            indicador.desenhar();
            centralizar("Buscando dispositivos...", 100, Tema::texto);
            dica("Esc: cancelar");
            return;
        }
        indicador.finalizar();
        const auto& dispositivos = BuscaBle::resultados();
        if (detalhes) {
            cabecalho("Dispositivo BLE");
            const auto& dispositivo = dispositivos[linha - 1];
            char rssi[16];
            sinal(dispositivo, rssi);
            centralizar(dispositivo.nome.empty() ? "Sem nome no anúncio" : dispositivo.nome.c_str(),
                        35, Tema::titulo, Layout::Fonte::destaque);
            centralizar(dispositivo.endereco.c_str(), 66, Tema::texto);
            centralizar(rssi, 88, Tema::secundario);
            dica("Esc: voltar à lista");
            return;
        }

        char titulo[48];
        snprintf(titulo, sizeof titulo, "Enumeração BLE (%u%s)", unsigned(dispositivos.size()),
                 dispositivos.size() == BuscaBle::limite ? " máx." : "");
        cabecalho(dispositivos.empty() ? "Enumeração BLE" : titulo);
        if (dispositivos.empty()) {
            const char* mensagem = estado == Estado::Falha ? "Falha na busca" : "Nenhum anúncio encontrado";
            centralizar(mensagem, 56, Tema::texto, Layout::Fonte::destaque);
            dica("Enter: buscar novamente   Esc: voltar");
            return;
        }

        const unsigned total = dispositivos.size() + 1;
        const unsigned inicio = inicioLista(linha);
        for (unsigned i = inicio; i < total && i < inicio + linhasVisiveis; ++i) {
            if (!i) {
                linhaLista(0, !linha, Icones::Bluetooth, "Nova busca");
                continue;
            }
            const auto& dispositivo = dispositivos[i - 1];
            char rssi[16];
            sinal(dispositivo, rssi);
            linhaLista(i - inicio, linha == i, Icones::Bluetooth, nome(dispositivo), rssi);
        }
        rolagemLista(inicio, total);
        dica(linha ? "Enter: detalhes   Esc: voltar" : "Enter: buscar novamente   Esc: voltar");
    }
}
