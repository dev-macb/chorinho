#include "RedesWifi.h"
#include "services/conectividade/BuscaWifi.h"
#include "ui/componentes/IndicadorEspera.h"
#include "ui/componentes/Lista.h"
#include <core/interface/Utf8.h>
#include <cstdio>

namespace RedesWifi {
    using namespace Menu;
    using BuscaWifi::Estado;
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
        BuscaWifi::fechar();
        visivel = false;
    }

    void ocultar() { indicador.finalizar(); }

    bool atualizar(bool primeiroPlano) {
        if (!visivel || estado != Estado::Buscando) return false;
        if (primeiroPlano) indicador.atualizar();
        if (iniciando) {
            iniciando = false;
            if (!BuscaWifi::iniciar()) estado = Estado::Falha;
            return estado == Estado::Falha;
        }
        estado = BuscaWifi::atualizar();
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
        const unsigned total = BuscaWifi::resultados().size() + 1;
        if (total == 1) return false;
        linha = (linha + (acao == Acao::Baixo ? 1 : total - 1)) % total;
        return true;
    }

    static void desenharDetalhes(const Wifi::Rede& rede) {
        cabecalho("Rede Wi-Fi");
        centralizar(Utf8::legivel(rede.nome).c_str(), 30, Tema::titulo, Layout::Fonte::destaque);
        char texto[32];
        snprintf(texto, sizeof texto, "%d dBm   Canal %u", rede.rssi, rede.canal);
        centralizar(texto, 58, Tema::texto);
        centralizar(Wifi::descrever(rede.autenticacao), 78, Tema::secundario);
        if (const char* motivo = Wifi::incompatibilidade(rede.autenticacao)) centralizar(motivo, 98, Tema::perigo);
        dica("Esc: voltar à lista");
    }

    void desenhar() {
        UI_TELA("redes_wifi");
        if (estado == Estado::Buscando) {
            cabecalho("Wi-Fi");
            indicador.desenhar();
            centralizar("Buscando redes...", 100, Tema::texto);
            dica("Esc: cancelar");
            return;
        }
        indicador.finalizar();
        const auto& redes = BuscaWifi::resultados();
        if (detalhes) {
            desenharDetalhes(redes[linha - 1]);
            return;
        }
        if (redes.empty()) {
            cabecalho("Wi-Fi");
            const char* mensagem = estado == Estado::Falha ? "Falha na busca" : "Nenhuma rede encontrada";
            centralizar(mensagem, 56, Tema::texto, Layout::Fonte::destaque);
            dica("Enter: buscar novamente   Esc: voltar");
            return;
        }

        char titulo[32];
        snprintf(titulo, sizeof titulo, "Redes Wi-Fi (%u%s)", unsigned(redes.size()),
                 redes.size() == Wifi::limiteRedes ? " máx." : "");
        cabecalho(titulo);
        const unsigned total = redes.size() + 1;
        const unsigned inicio = inicioLista(linha);
        for (unsigned i = inicio; i < total && i < inicio + linhasVisiveis; ++i) {
            if (!i) {
                linhaLista(0, !linha, Icones::Wifi, "Nova busca");
                continue;
            }
            const auto& rede = redes[i - 1];
            char sinal[16];
            snprintf(sinal, sizeof sinal, "%d dBm", rede.rssi);
            linhaLista(i - inicio, linha == i, Icones::Wifi, Utf8::legivel(rede.nome).c_str(), sinal);
        }
        rolagemLista(inicio, total);
        dica(linha ? "Enter: detalhes   Esc: voltar" : "Enter: buscar novamente   Esc: voltar");
    }
}
