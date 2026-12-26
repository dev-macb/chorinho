#include "Instalados.h"
#include "ExecucaoApp.h"
#include "QuadroApp.h"
#include "services/apps/AppsSD.h"
#include "services/armazenamento/TarefaSD.h"
#include "ui/componentes/Lista.h"

namespace AppsInstalados {
    using namespace Menu;

    enum class Tela { Fechada, Lendo, Cancelando, Catalogo, Erro, LendoApp, PreparandoApp, Executando, Encerrando, ErroApp };
    static Tela tela = Tela::Fechada;
    static Cartao::TarefaSD tarefa;
    static AppsSD::Leitura leitura;
    static AppsSD::Estado resultado;
    static unsigned linha;
    static uint32_t ultimaConsulta;
    static const char* mensagem;
    static Apps::CodigoLua codigo;
    static Apps::DadosSalvos dados;
    static std::string gravacao;
    static bool falhaGravacao, erroExecucao;
    static char erroApp[192];

    static const Apps::Manifesto& selecionado() {
        return leitura.catalogo.gerenciar()[leitura.instalados[linha]].manifesto;
    }

    static void encerrar(Tela destino) {
        AppsSD::fechar();
        leitura = AppsSD::Leitura{};
        codigo = Apps::CodigoLua{};
        dados = Apps::DadosSalvos{};
        gravacao = std::string{};
        tela = destino;
    }

    static void falhar(const char* texto) {
        mensagem = texto;
        encerrar(Tela::Erro);
    }

    static bool carregar() {
        resultado = AppsSD::carregar(leitura);
        return resultado == AppsSD::Estado::Pronto;
    }

    static bool carregarApp() {
        mensagem = AppsSD::lerPrincipal(selecionado().id, codigo);
        if (!mensagem) AppsSD::lerEstado(selecionado().id, dados.json);
        resultado = AppsSD::presente() ? AppsSD::Estado::Pronto : AppsSD::Estado::Removido;
        return !mensagem && resultado == AppsSD::Estado::Pronto;
    }

    static bool falharApp(const char* texto, bool leituraCodigo = false) {
        snprintf(erroApp, sizeof erroApp, "%s%s", leituraCodigo ? "principal.lua: " : "",
                 texto ? texto : "Erro no app");
        tela = Tela::ErroApp;
        return true;
    }

    void abrir() {
        linha = 0;
        tela = Tela::Lendo;
        if (!tarefa.iniciar(Cartao::Operacao::Montar, carregar, millis())) falhar("Falha ao iniciar a leitura");
    }

    bool aberta() { return tela != Tela::Fechada; }
    bool executando() { return tela == Tela::Executando; }

    static bool gravarEstado() {
        const bool salvo = AppsSD::gravarEstado(selecionado().id, gravacao);
        resultado = salvo || AppsSD::presente() ? AppsSD::Estado::Pronto : AppsSD::Estado::Removido;
        return salvo;
    }

    static bool iniciarGravacao() {
        if (!dados.pendente || tarefa.ocupada()) return false;
        dados.pendente = false;
        gravacao = dados.json;
        if (tarefa.iniciar(Cartao::Operacao::SalvarEstado, gravarEstado, millis())) return true;
        gravacao = std::string{};
        falhaGravacao = true;
        return false;
    }

    static bool concluirApp() {
        iniciarGravacao();
        if (tarefa.ocupada()) return false;
        dados = Apps::DadosSalvos{};
        if (falhaGravacao && !erroExecucao) return falharApp("Falha ao gravar salvos/estado.json");
        tela = erroExecucao ? Tela::ErroApp : Tela::Catalogo;
        return true;
    }

    static bool resultadoApp(ExecucaoApp::Resultado passo, bool primeiroQuadro = false) {
        switch (passo) {
            case ExecucaoApp::Resultado::Ativo: return false;
            case ExecucaoApp::Resultado::Erro:
                falharApp(ExecucaoApp::erro());
                erroExecucao = true;
                // Aguarde a última gravação mesmo se algum callback tiver falhado.
                tela = Tela::Encerrando;
                concluirApp();
                return true;
            case ExecucaoApp::Resultado::Saiu:
                tela = Tela::Encerrando;
                concluirApp();
                return true;
            case ExecucaoApp::Resultado::Quadro:
                if (!primeiroQuadro) {
                    UI_PARCIAL();
                    UI_TELA("apps_execucao");
                    QuadroApp::apresentar();
                }
                return primeiroQuadro;
        }
        return false;
    }

    void suspender() { if (executando()) resultadoApp(ExecucaoApp::suspender(), true); }
    void retomar() { if (executando()) resultadoApp(ExecucaoApp::retomar(), true); }

    bool atualizar(bool visivel) {
        const auto agora = millis();
        if (tarefa.ocupada() && tarefa.estado().operacao() == Cartao::Operacao::SalvarEstado) {
            const auto situacao = tarefa.consultar(agora, 0);
            if (situacao == Cartao::Situacao::Sucesso || situacao == Cartao::Situacao::Falha) {
                gravacao = std::string{};
                falhaGravacao = situacao == Cartao::Situacao::Falha;
                ultimaConsulta = agora;
                if (resultado == AppsSD::Estado::Removido) {
                    if (executando()) ExecucaoApp::liberar();
                    falhar("Cartão removido durante a gravação");
                    return true;
                }
            }
        }
        if (tarefa.ocupada() && tarefa.estado().operacao() != Cartao::Operacao::SalvarEstado) {
            const bool abrindoApp = tarefa.estado().operacao() == Cartao::Operacao::Ler;
            switch (tarefa.consultar(agora, 0)) {
                case Cartao::Situacao::Aguardar:
                case Cartao::Situacao::Exibir: return false;
                case Cartao::Situacao::Cancelada:
                    codigo = Apps::CodigoLua{};
                    dados = Apps::DadosSalvos{};
                    if (abrindoApp && resultado != AppsSD::Estado::Removido) tela = Tela::Catalogo;
                    else if (abrindoApp) falhar("Cartão removido");
                    else encerrar(Tela::Fechada);
                    return true;
                case Cartao::Situacao::Sucesso:
                    tela = abrindoApp ? Tela::PreparandoApp : Tela::Catalogo;
                    ultimaConsulta = agora;
                    return true;
                case Cartao::Situacao::Falha:
                    if (abrindoApp && resultado != AppsSD::Estado::Removido) return falharApp(mensagem, true);
                    if (resultado == AppsSD::Estado::Indisponivel) falhar("Cartão indisponível");
                    else if (resultado == AppsSD::Estado::Removido) falhar("Cartão removido");
                    else falhar("Erro ao ler /apps");
                    return true;
            }
        }
        if (tela == Tela::Encerrando) return concluirApp();
        if (tela == Tela::PreparandoApp && visivel) {
            if (!AppsSD::presente()) { falhar("Cartão removido"); return true; }
            tela = Tela::Executando;
            const auto passo = ExecucaoApp::abrir(selecionado().id, codigo, leitura.config.som, dados);
            codigo = Apps::CodigoLua{};
            return resultadoApp(passo, true);
        }
        if (!tarefa.ocupada() && (tela == Tela::Catalogo || executando() || tela == Tela::ErroApp) &&
            agora - ultimaConsulta >= 2000) {
            ultimaConsulta = agora;
            if (!AppsSD::presente()) {
                if (executando()) ExecucaoApp::liberar();
                falhar("Cartão removido");
                return true;
            }
        }
        if (!executando()) return false;
        const bool redesenhar = visivel && resultadoApp(ExecucaoApp::atualizar());
        if (executando()) iniciarGravacao();
        return redesenhar;
    }

    bool tratar(Acao acao) {
        if (executando() || tela == Tela::Encerrando) return false;
        if (tela == Tela::ErroApp && (acao == Acao::Voltar || acao == Acao::Confirmar)) {
            tela = Tela::Catalogo;
            return true;
        }
        if (acao == Acao::Voltar) {
            if (tela == Tela::Cancelando) return false;
            if (tarefa.ocupada()) {
                tarefa.cancelarLeitura();
                tela = Tela::Cancelando;
            } else if (tela == Tela::PreparandoApp) {
                codigo = Apps::CodigoLua{};
                dados = Apps::DadosSalvos{};
                tela = Tela::Catalogo;
            } else encerrar(Tela::Fechada);
            return true;
        }
        if (tela == Tela::Erro && acao == Acao::Confirmar) {
            abrir();
            return true;
        }
        if (tela != Tela::Catalogo) return false;
        const unsigned total = leitura.instalados.size();
        if (acao == Acao::Confirmar && total) {
            dados = Apps::DadosSalvos{};
            falhaGravacao = erroExecucao = false;
            tela = Tela::LendoApp;
            if (!tarefa.iniciar(Cartao::Operacao::Ler, carregarApp, millis())) return falharApp("Falha ao iniciar a leitura", true);
            return true;
        }
        if (total < 2 || (acao != Acao::Cima && acao != Acao::Baixo)) return false;
        linha = (linha + (acao == Acao::Baixo ? 1 : total - 1)) % total;
        return true;
    }

    static void desenharErroApp() {
        UI_TELA("apps_erro_execucao");
        auto& display = M5Cardputer.Display;
        fonte();
        display.setTextColor(Tema::texto);
        const char* inicio = erroApp;
        for (int y = 29; *inicio && y <= 109; y += 16) {
            char trecho[sizeof erroApp];
            size_t tamanho = 0;
            while (*inicio && *inicio != '\n') {
                const char* fim = inicio + 1;
                while ((*fim & 0xc0) == 0x80) ++fim;
                const size_t bytes = fim - inicio;
                if (tamanho + bytes >= sizeof trecho) break;
                memcpy(trecho + tamanho, inicio, bytes);
                trecho[tamanho + bytes] = 0;
                if (tamanho && display.textWidth(trecho) > Layout::util) break;
                tamanho += bytes;
                inicio = fim;
            }
            trecho[tamanho] = 0;
            nomeLimitado(trecho, Layout::margem, y, Layout::util);
            if (*inicio == '\n') ++inicio;
        }
        dica(falhaGravacao && erroExecucao ? "Falha ao salvar   Enter / Esc: voltar" : "Enter / Esc: voltar");
    }

    void desenhar() {
        const bool exibirNome = tela == Tela::LendoApp || tela == Tela::PreparandoApp || executando() ||
                                tela == Tela::Encerrando || tela == Tela::ErroApp;
        cabecalho(exibirNome ? selecionado().nome.c_str() : "Apps instalados");
        switch (tela) {
            case Tela::Fechada: return;
            case Tela::Lendo:
            case Tela::LendoApp:
            case Tela::PreparandoApp:
            case Tela::Cancelando:
                UI_TELA("apps_leitura");
                centralizar(tela == Tela::Cancelando ? "Cancelando leitura..." :
                            tela == Tela::Lendo ? "Lendo apps..." : "Abrindo app...", 55, Tema::texto);
                if (tela != Tela::Cancelando) dica("Esc: cancelar");
                return;
            case Tela::Executando:
                UI_TELA("apps_execucao");
                QuadroApp::apresentar();
                return;
            case Tela::Encerrando:
                UI_TELA("apps_gravacao");
                centralizar("Salvando dados do app...", 55, Tema::texto);
                return;
            case Tela::ErroApp: desenharErroApp(); return;
            case Tela::Erro:
                UI_TELA("apps_erro");
                centralizar(mensagem, 55, Tema::texto, Layout::Fonte::destaque);
                dica("Enter: tentar de novo   Esc: voltar");
                return;
            case Tela::Catalogo: break;
        }

        const unsigned total = leitura.instalados.size();
        if (!total) {
            UI_TELA("apps_vazio");
            centralizar(leitura.catalogo.gerenciar().empty() ? "Nenhum app em /apps" : "Nenhum app visível para abrir",
                        55, Tema::texto, Layout::Fonte::destaque);
        } else {
            UI_TELA("apps_instalados");
            const unsigned inicio = inicioLista(linha);
            for (unsigned i = inicio; i < total && i < inicio + linhasVisiveis; ++i) {
                const auto& app = leitura.catalogo.gerenciar()[leitura.instalados[i]].manifesto;
                linhaLista(i - inicio, linha == i, Icones::Instalados, app.nome.c_str(), app.versao.c_str());
            }
            rolagemLista(inicio, total);
        }
        dica(leitura.catalogo.excedeu() ? "Limite: 32 apps   Enter: abrir   Esc: voltar" :
             total ? "Enter: abrir   Esc: voltar" : "Esc: voltar");
    }
}
