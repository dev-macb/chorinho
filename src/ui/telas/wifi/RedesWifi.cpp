#include "RedesWifi.h"
#include "services/conectividade/BuscaWifi.h"
#include "services/conectividade/ConexaoWifi.h"
#include "services/conectividade/RedeSalva.h"
#include "ui/componentes/CampoTexto.h"
#include "ui/componentes/Confirmacao.h"
#include "ui/componentes/IndicadorEspera.h"
#include "ui/componentes/Lista.h"
#include <core/conectividade/FluxoWifi.h>
#include <core/interface/Utf8.h>
#include <cstdio>

namespace RedesWifi {
    using namespace Menu;
    using Campo = CampoTexto<Wifi::maximoSenha>;
    static Campo campo;
    static IndicadorEspera indicador;

    struct Servicos {
        bool iniciarBusca() { return BuscaWifi::iniciar(); }
        Wifi::EstadoBusca atualizarBusca() { return BuscaWifi::atualizar(); }
        void fecharBusca() { BuscaWifi::fechar(); }
        const std::vector<Wifi::Rede>& redes() const { return BuscaWifi::resultados(); }

        Wifi::Conexao::Estado estado() const { return ConexaoWifi::estado(); }
        Wifi::Falha falha() const { return ConexaoWifi::falha(); }
        bool conectadaA(const Wifi::Rede& rede) const { return ConexaoWifi::conectadaA(rede); }
        void conectar(const Wifi::Rede& rede) { ConexaoWifi::conectar(rede, campo.entrada.texto()); }
        bool conectarLembrada(const Wifi::Rede& rede) { return ConexaoWifi::conectarLembrada(rede); }
        void desconectar() { ConexaoWifi::desconectar(); }

        void carregarLembrada() { RedeSalva::carregar(); }
        const std::string& nomeLembrado() const { return RedeSalva::nome(); }
        bool lembrar() { return ConexaoWifi::lembrar(); }
        bool esquecer() { return RedeSalva::esquecer(); }

        void limparSenha() { campo.entrada.limpar(); }
        void abrirSenha() {
            limparSenha();
            campo.abrir("", true);
        }
    };

    using Fluxo = Wifi::Fluxo<Servicos>;
    using Vista = Fluxo::Vista;
    static Servicos servicos;
    static Fluxo fluxo(servicos);

    bool aberta() { return fluxo.aberta(); }
    void abrir() { fluxo.abrir(millis()); }
    void ocultar() { indicador.finalizar(); }
    void suspender() { fluxo.suspender(); }
    void retomar() { campo.sincronizar(); }
    bool digitando() { return fluxo.digitando(); }

    bool atualizar(bool primeiroPlano) {
        if (primeiroPlano && fluxo.aberta() && fluxo.esperando()) indicador.atualizar();
        return fluxo.atualizar(millis());
    }

    bool tratar(Acao acao) {
        const bool redesenhar = fluxo.tratar(acao, millis());
        if (!fluxo.aberta()) indicador.finalizar();
        return redesenhar;
    }

    static void desenharCampo() {
        const char* aviso = fluxo.aviso();
        campo.desenhar(51);
        centralizar(aviso ? aviso : "Tab: mostrar / ocultar", 91, aviso ? Tema::perigo : Tema::secundario);
    }

    bool editar() {
        if (!fluxo.digitando()) return false;
        switch (campo.ler()) {
            case Campo::Nenhum: return false;
            case Campo::Limite: fluxo.avisarSenha("Use no máximo 63 caracteres"); break;
            case Campo::Alterado: fluxo.avisarSenha(nullptr); break;
            case Campo::Cancelar: fluxo.cancelarSenha(); return true;
            case Campo::Confirmar:
                if (fluxo.confirmarSenha(campo.entrada.texto())) return true;
                break;
        }
        UI_PARCIAL();
        auto& tela = M5Cardputer.Display;
        tela.startWrite();
        limparFaixa(51, Layout::Campo::altura);
        limparFaixa(91, 14);
        desenharCampo();
        tela.endWrite();
        return false;
    }

    static void desenharEspera(const char* mensagem) {
        cabecalho("Wi-Fi");
        indicador.desenhar();
        centralizar(mensagem, 100, Tema::texto);
        dica("Esc: cancelar");
    }

    static void desenharDetalhes() {
        const auto& rede = fluxo.escolhida();
        cabecalho("Rede Wi-Fi");
        centralizar(Utf8::legivel(rede.nome).c_str(), 30, Tema::titulo, Layout::Fonte::destaque);
        char texto[32];
        snprintf(texto, sizeof texto, "%d dBm   Canal %u", rede.rssi, rede.canal);
        centralizar(texto, 58, Tema::texto);
        centralizar(Wifi::descrever(rede.autenticacao), 78, Tema::secundario);
        const char* incompatibilidade = Wifi::incompatibilidade(rede.autenticacao);
        const char* aviso = incompatibilidade ? incompatibilidade : fluxo.aviso();
        if (aviso) centralizar(aviso, 98, Tema::perigo);
        else if (fluxo.lembrada(rede)) centralizar("Rede lembrada", 98, Tema::ativo);
        dica(incompatibilidade ? "Esc: voltar à lista" :
             ConexaoWifi::conectadaA(rede) ? "Enter: ver conexão   Esc: voltar" :
             Wifi::pedeSenha(rede.autenticacao) && !fluxo.lembrada(rede) ? "Enter: digitar a senha   Esc: voltar" :
             "Enter: conectar   Esc: voltar");
    }

    static void desenharConexao() {
        cabecalho("Conexão Wi-Fi");
        if (!fluxo.conectada()) {
            const char* motivo = Wifi::descrever(ConexaoWifi::falha());
            centralizar(*motivo ? motivo : "Desconectado", 56, Tema::texto, Layout::Fonte::destaque);
            dica("Enter: buscar redes   Esc: voltar");
            return;
        }
        centralizar(Utf8::legivel(ConexaoWifi::nome()).c_str(), 26, Tema::titulo, Layout::Fonte::destaque);
        const bool desconectar = fluxo.opcao() == Fluxo::Desconectar;
        char texto[40];
        snprintf(texto, sizeof texto, "%s   %d dBm", ConexaoWifi::ip().c_str(), ConexaoWifi::sinal());
        centralizar(texto, 50, Tema::texto);
        linhaLista(2, !desconectar, Icones::Wifi, "Buscar redes");
        linhaLista(3, desconectar, Icones::Voltar, "Desconectar");
        dica(desconectar ? "Enter: desconectar   Esc: voltar" : "Enter: buscar redes   Esc: voltar");
    }

    static void desenharPergunta() {
        cabecalho("Wi-Fi");
        const bool sim = fluxo.confirma();
        const char* aviso = fluxo.aviso();
        if (fluxo.vista() == Vista::Esquecer) {
            const auto nome = Utf8::legivel(RedeSalva::nome());
            confirmar("Esquecer esta rede?", aviso ? aviso : nome.c_str(), "Esquecer", sim, true);
            return;
        }
        const char* detalhe = !fluxo.haLembrada() ? "A senha fica gravada sem cifra" :
                              RedeSalva::nome() == ConexaoWifi::nome() ? "Atualiza a senha gravada" :
                              "Substitui a rede lembrada";
        confirmar("Lembrar esta rede?", aviso ? aviso : detalhe, "Lembrar", sim);
    }

    static void desenharRedes() {
        const auto& redes = BuscaWifi::resultados();
        const char* mensagem = fluxo.buscaFalhou() ? "Falha na busca" : "Nenhuma rede encontrada";
        if (redes.empty() && !fluxo.haLembrada()) {
            cabecalho("Wi-Fi");
            centralizar(mensagem, 56, Tema::texto, Layout::Fonte::destaque);
            dica("Enter: buscar novamente   Esc: voltar");
            return;
        }
        char titulo[32];
        if (redes.empty()) snprintf(titulo, sizeof titulo, "%s", mensagem);
        else snprintf(titulo, sizeof titulo, "Redes Wi-Fi (%u%s)", unsigned(redes.size()),
                 redes.size() == Wifi::limiteRedes ? " máx." : "");
        cabecalho(titulo);
        const unsigned linha = fluxo.linha(), total = fluxo.totalLinhas();
        const unsigned inicio = inicioLista(linha);
        for (unsigned i = inicio; i < total && i < inicio + linhasVisiveis; ++i) {
            if (!i) {
                linhaLista(0, !linha, Icones::Wifi, "Nova busca");
                continue;
            }
            if (fluxo.emEsquecer(i)) {
                linhaLista(i - inicio, linha == i, Icones::Excluir, "Esquecer rede lembrada");
                continue;
            }
            const auto& rede = redes[i - 1];
            const bool atual = ConexaoWifi::conectadaA(rede);
            char sinal[16];
            snprintf(sinal, sizeof sinal, "%d dBm", rede.rssi);
            linhaLista(i - inicio, linha == i, Icones::Wifi, Utf8::legivel(rede.nome).c_str(),
                       atual ? "Conectada" : sinal, atual);
        }
        rolagemLista(inicio, total);
        dica(fluxo.emEsquecer(linha) ? "Enter: esquecer   Esc: voltar" :
             linha ? "Enter: detalhes   Esc: voltar" : "Enter: buscar novamente   Esc: voltar");
    }

    void desenhar() {
        UI_TELA("redes_wifi");
        if (fluxo.esperando()) {
            desenharEspera(fluxo.buscando() ? "Buscando redes..." : "Conectando...");
            return;
        }
        indicador.finalizar();
        switch (fluxo.vista()) {
            case Vista::Detalhes: desenharDetalhes(); break;
            case Vista::Conexao: desenharConexao(); break;
            case Vista::Lembrar:
            case Vista::Esquecer: desenharPergunta(); break;
            case Vista::Senha:
                cabecalho("Senha da rede");
                desenharCampo();
                dica("Enter: conectar   Esc: cancelar");
                break;
            default: desenharRedes(); break;
        }
    }
}
