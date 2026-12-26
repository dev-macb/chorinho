#include "Gerenciar.h"
#include "services/apps/AppsSD.h"
#include "services/armazenamento/TarefaSD.h"
#include "ui/componentes/Confirmacao.h"
#include "ui/componentes/Lista.h"
#include <core/interface/Confirmacao.h>
#include <cstdio>

namespace AppsGerenciar {
    using namespace Menu;

    enum class Tela { Fechada, Ocupada, Raiz, Projetos, Detalhes, Acoes, ConfirmarRemocao, ConfirmarDados, ConfirmarConfig, Erro, Mensagem };
    enum Opcao : unsigned { Voltar, AtualizarLista, Som, Projetos, TotalOpcoes };
    enum AcaoApp : unsigned { VoltarDetalhes, Visibilidade, ApagarDados, Remover, TotalAcoes };
    static Tela tela = Tela::Fechada, retorno;
    static Cartao::TarefaSD tarefa;
    static AppsSD::Leitura leitura;
    static Apps::ConfigApps novaConfig;
    static AppsSD::Estado estado;
    static std::string pastaAcao;
    static EscolhaConfirmacao confirmacao;
    // Na lista de projetos, a linha 0 é Voltar.
    static unsigned opcao, linha, acaoDetalhe, paginaDetalhes;
    static uint32_t ultimaConsulta;
    static const char* mensagem;
    static const char* avisoOperacao;
    static bool cancelar, maisDetalhes;

    static unsigned total() { return 1 + leitura.catalogo.gerenciar().size(); }

    static const Apps::AppCatalogado& selecionado() {
        return leitura.catalogo.gerenciar()[linha - 1];
    }

    static void encerrar(Tela destino) {
        AppsSD::fechar();
        leitura = AppsSD::Leitura{};
        novaConfig = Apps::ConfigApps{};
        pastaAcao = std::string{};
        tela = destino;
    }

    static void falhar(const char* texto) {
        mensagem = texto;
        encerrar(Tela::Erro);
    }

    static bool avisar(const char* texto, Tela destino) {
        mensagem = texto;
        retorno = destino;
        tela = Tela::Mensagem;
        return true;
    }

    static bool carregar() {
        estado = AppsSD::carregar(leitura);
        return estado == AppsSD::Estado::Pronto;
    }

    static bool recarregar() {
        estado = AppsSD::atualizar(leitura);
        return estado == AppsSD::Estado::Pronto;
    }

    static bool salvarConfig() {
        if (!AppsSD::gravarConfig(novaConfig)) avisoOperacao = "Falha ao gravar config.json";
        return recarregar();
    }

    static bool remover() {
        switch (AppsSD::remover(pastaAcao)) {
            case AppsSD::Remocao::Removido: break;
            case AppsSD::Remocao::NomeInvalido: avisoOperacao = "Nome de pasta inválido"; break;
            case AppsSD::Remocao::Profundidade: avisoOperacao = "A pasta excede quatro níveis"; break;
            case AppsSD::Remocao::Falha: avisoOperacao = "Remoção incompleta. Confira a pasta"; break;
        }
        return recarregar();
    }

    static bool apagarDados() {
        switch (AppsSD::apagarEstado(pastaAcao)) {
            case AppsSD::Limpeza::Apagado: avisoOperacao = "Dados apagados"; break;
            case AppsSD::Limpeza::SemDados: avisoOperacao = "O app não tem dados salvos"; break;
            case AppsSD::Limpeza::Falha: avisoOperacao = "Falha ao apagar os dados"; break;
        }
        return recarregar();
    }

    static bool iniciar(Cartao::Operacao op, bool (*funcao)(), Tela destino) {
        avisoOperacao = nullptr;
        cancelar = false;
        retorno = destino;
        if (tarefa.iniciar(op, funcao, millis())) {
            tela = Tela::Ocupada;
            return true;
        }
        if (op == Cartao::Operacao::Montar) {
            falhar("Falha ao iniciar a leitura");
            return true;
        }
        return avisar("Falha ao iniciar a operação", destino);
    }

    void abrir() {
        opcao = Voltar;
        linha = 0;
        iniciar(Cartao::Operacao::Montar, carregar, Tela::Raiz);
    }

    bool aberta() { return tela != Tela::Fechada; }

    static void reencontrar() {
        const auto& apps = leitura.catalogo.gerenciar();
        for (unsigned i = 0; i < apps.size(); ++i) {
            if (apps[i].pasta != pastaAcao) continue;
            linha = 1 + i;
            return;
        }
        if (linha >= total()) linha = total() - 1;
        if (retorno == Tela::Acoes) retorno = Tela::Projetos;
    }

    bool atualizar(bool) {
        const auto agora = millis();
        if (tela == Tela::Ocupada) {
            const auto op = tarefa.estado().operacao();
            switch (tarefa.consultar(agora, 0)) {
                case Cartao::Situacao::Aguardar:
                case Cartao::Situacao::Exibir: return false;
                case Cartao::Situacao::Cancelada: encerrar(Tela::Fechada); return true;
                case Cartao::Situacao::Falha:
                    falhar(estado == AppsSD::Estado::Removido ? "Cartão removido" :
                           estado == AppsSD::Estado::Indisponivel ? "Cartão indisponível" : "Erro ao ler /apps");
                    return true;
                case Cartao::Situacao::Sucesso:
                    ultimaConsulta = agora;
                    reencontrar();
                    if (op == Cartao::Operacao::SalvarConfig) novaConfig = Apps::ConfigApps{};
                    if (avisoOperacao) return avisar(avisoOperacao, retorno);
                    tela = retorno;
                    return true;
            }
        }
        if (!aberta() || tela == Tela::Erro || agora - ultimaConsulta < 2000) return false;
        ultimaConsulta = agora;
        if (AppsSD::presente()) return false;
        falhar("Cartão removido");
        return true;
    }

    static bool editarConfig(bool visibilidade) {
        novaConfig = leitura.config;
        pastaAcao.clear();
        retorno = visibilidade ? Tela::Acoes : Tela::Raiz;
        if (visibilidade) {
            pastaAcao = selecionado().pasta;
            if (!Apps::Detalhe::idValido(pastaAcao)) return avisar("Nome de pasta inválido", retorno);
            if (!Apps::alternarVisibilidade(novaConfig, pastaAcao)) return avisar("Lista de ocultos cheia", retorno);
        } else novaConfig.som = !novaConfig.som;
        if (leitura.estadoConfig != Apps::EstadoConfig::Invalida)
            return iniciar(Cartao::Operacao::SalvarConfig, salvarConfig, retorno);
        confirmacao = {};
        tela = Tela::ConfirmarConfig;
        return true;
    }

    static bool navegar(unsigned& posicao, unsigned quantidade, Acao acao) {
        if (acao != Acao::Cima && acao != Acao::Baixo) return false;
        posicao = (posicao + (acao == Acao::Baixo ? 1 : quantidade - 1)) % quantidade;
        return true;
    }

    static bool tratarRaiz(Acao acao) {
        if (acao == Acao::Voltar || (opcao == Voltar && acao == Acao::Confirmar)) {
            encerrar(Tela::Fechada);
            return true;
        }
        if (acao != Acao::Confirmar) return navegar(opcao, TotalOpcoes, acao);
        if (opcao == Som) return editarConfig(false);
        if (opcao == AtualizarLista) {
            pastaAcao.clear();
            return iniciar(Cartao::Operacao::Ler, recarregar, Tela::Raiz);
        }
        linha = 0;
        tela = Tela::Projetos;
        return true;
    }

    static bool tratarProjetos(Acao acao) {
        if (acao == Acao::Voltar || (!linha && acao == Acao::Confirmar)) {
            tela = Tela::Raiz;
            return true;
        }
        if (acao != Acao::Confirmar) return navegar(linha, total(), acao);
        paginaDetalhes = 0;
        tela = Tela::Detalhes;
        return true;
    }

    static bool tratarAcoes(Acao acao) {
        if (acao == Acao::Voltar || (acaoDetalhe == VoltarDetalhes && acao == Acao::Confirmar)) {
            tela = Tela::Detalhes;
            return true;
        }
        if (acao != Acao::Confirmar) return navegar(acaoDetalhe, TotalAcoes, acao);
        if (acaoDetalhe == Visibilidade) return editarConfig(true);
        if (!Apps::Detalhe::idValido(selecionado().pasta)) return avisar("Nome de pasta inválido. Use o explorador", Tela::Acoes);
        confirmacao = {};
        tela = acaoDetalhe == ApagarDados ? Tela::ConfirmarDados : Tela::ConfirmarRemocao;
        return true;
    }

    static bool tratarConfirmacao(Acao acao) {
        const bool config = tela == Tela::ConfirmarConfig;
        const bool dados = tela == Tela::ConfirmarDados;
        switch (confirmacao.aplicar(acao)) {
            case EscolhaConfirmacao::Resultado::Aguardar: return acao == Acao::Esquerda || acao == Acao::Direita;
            case EscolhaConfirmacao::Resultado::Cancelar:
                tela = config ? retorno : Tela::Acoes;
                return true;
            case EscolhaConfirmacao::Resultado::Confirmar:
                if (config) return iniciar(Cartao::Operacao::SalvarConfig, salvarConfig, retorno);
                pastaAcao = selecionado().pasta;
                return dados ? iniciar(Cartao::Operacao::Excluir, apagarDados, Tela::Acoes)
                             : iniciar(Cartao::Operacao::Excluir, remover, Tela::Projetos);
        }
        return false;
    }

    bool tratar(Acao acao) {
        switch (tela) {
            case Tela::Fechada: return false;
            case Tela::Ocupada:
                if (acao != Acao::Voltar || cancelar || tarefa.estado().operacao() != Cartao::Operacao::Montar) return false;
                tarefa.cancelarLeitura();
                cancelar = true;
                return true;
            case Tela::Raiz: return tratarRaiz(acao);
            case Tela::Projetos: return tratarProjetos(acao);
            case Tela::Detalhes:
                if (acao == Acao::Voltar) tela = Tela::Projetos;
                else if (acao == Acao::Confirmar) { tela = Tela::Acoes; acaoDetalhe = VoltarDetalhes; }
                else if (acao == Acao::Cima && paginaDetalhes) --paginaDetalhes;
                else if (acao == Acao::Baixo && maisDetalhes) ++paginaDetalhes;
                else return false;
                return true;
            case Tela::Acoes: return tratarAcoes(acao);
            case Tela::ConfirmarRemocao:
            case Tela::ConfirmarDados:
            case Tela::ConfirmarConfig: return tratarConfirmacao(acao);
            case Tela::Mensagem:
                if (acao != Acao::Confirmar && acao != Acao::Voltar) return false;
                tela = retorno;
                return true;
            case Tela::Erro:
                if (acao == Acao::Confirmar) abrir();
                else if (acao == Acao::Voltar) encerrar(Tela::Fechada);
                else return false;
                return true;
        }
        return false;
    }

    static const char* recusa(Apps::Situacao situacao) {
        switch (situacao) {
            case Apps::Situacao::Valido: return nullptr;
            case Apps::Situacao::Incompativel: return "Versão da API incompatível";
            case Apps::Situacao::ManifestoAusente: return "manifesto.json ausente";
            case Apps::Situacao::ManifestoGrande: return "manifesto.json excede 2 KiB";
            case Apps::Situacao::ManifestoInvalido: return "manifesto.json inválido";
            case Apps::Situacao::IdDiferente: return "ID diferente do nome da pasta";
            case Apps::Situacao::CodigoAusente: return "principal.lua ausente ou inválido";
        }
        return nullptr;
    }

    static void desenharRaiz() {
        UI_TELA("apps_gerenciar");
        cabecalho("Gerenciar apps");
        const auto inicio = inicioLista(opcao);
        for (unsigned i = inicio; i < TotalOpcoes && i < inicio + linhasVisiveis; ++i) {
            const unsigned y = i - inicio;
            const bool foco = i == opcao;
            if (i == Voltar) linhaLista(y, foco, Icones::Voltar, "Voltar");
            else if (i == AtualizarLista) linhaLista(y, foco, Icones::Gerenciar, "Atualizar lista");
            else if (i == Som) linhaLista(y, foco, Icones::AltoFalante, "Som dos apps",
                                        leitura.config.som ? "Ligado" : "Desligado", leitura.config.som);
            else {
                char quantidade[8];
                snprintf(quantidade, sizeof quantidade, "%u", unsigned(leitura.catalogo.gerenciar().size()));
                linhaLista(y, foco, Icones::Instalados, "Projetos", quantidade);
            }
        }
        rolagemLista(inicio, TotalOpcoes);
        if (opcao == Som && leitura.estadoConfig == Apps::EstadoConfig::Invalida) dica("config.json inválido   Enter: ajustar");
        else dica("Enter: selecionar   Esc: voltar");
    }

    static void desenharProjetos() {
        UI_TELA("apps_projetos");
        cabecalho("Projetos");
        const auto inicio = inicioLista(linha);
        const auto& apps = leitura.catalogo.gerenciar();
        for (unsigned i = inicio; i < total() && i < inicio + linhasVisiveis; ++i) {
            if (!i) {
                linhaLista(0, !linha, Icones::Voltar, "Voltar");
                continue;
            }
            const auto& app = apps[i - 1];
            const bool valido = app.situacao == Apps::Situacao::Valido;
            const bool oculto = Apps::Catalogo::oculto(app, leitura.config);
            const char* status = valido ? (oculto ? "Oculto" : "Válido") :
                app.situacao == Apps::Situacao::Incompativel ? "Incompatível" : "Inválido";
            linhaLista(i - inicio, i == linha, Icones::Instalados, app.nome().c_str(), status, valido && !oculto);
        }
        if (apps.empty()) centralizar("Nenhum app em /apps", 70, Tema::secundario);
        rolagemLista(inicio, total());
        if (leitura.catalogo.excedeu()) dica("Limite de 32 apps   Enter: selecionar");
        else dica(linha ? "Enter: detalhes   Esc: voltar" : "Enter: selecionar   Esc: voltar");
    }

    static void desenharDetalhes() {
        UI_TELA("apps_detalhes");
        cabecalho("Detalhes do app");
        const auto& app = selecionado();
        auto& display = M5Cardputer.Display;
        fonte(Layout::Fonte::titulo);
        display.setTextColor(Tema::titulo);
        nomeLimitado(app.nome().c_str(), Layout::margem, 25, Layout::util);
        fonte();
        display.setTextColor(Tema::secundario);
        const std::string meta = app.manifesto.versao.empty() ? app.pasta : app.pasta + "  v" + app.manifesto.versao;
        nomeLimitado(meta.c_str(), Layout::margem, 47, Layout::util);
        const auto* motivo = recusa(app.situacao);
        if (motivo) centralizar(motivo, 64, Tema::perigo);
        const auto& descricao = app.manifesto.descricao;
        const auto* inicio = descricao.c_str();
        const unsigned linhas = motivo ? 3 : 4;
        unsigned num = 0, visiveis = 0;
        fonte();
        display.setTextColor(Tema::texto);
        while (*inicio && visiveis < linhas) {
            char trecho[241];
            const char* fim = inicio;
            const char* espaco = nullptr;
            while (*fim) {
                const char* proximo = fim + 1;
                while ((*proximo & 0xc0) == 0x80) ++proximo;
                const auto bytes = proximo - inicio;
                memcpy(trecho, inicio, bytes);
                trecho[bytes] = 0;
                if (fim != inicio && display.textWidth(trecho) > Layout::util) {
                    if (espaco) fim = espaco;
                    break;
                }
                if (*fim == ' ' && fim != inicio) espaco = fim;
                fim = proximo;
            }
            if (num++ >= paginaDetalhes) {
                const auto bytes = fim - inicio;
                memcpy(trecho, inicio, bytes);
                trecho[bytes] = 0;
                display.drawString(trecho, Layout::margem, (motivo ? 80 : 64) + 13 * visiveis++);
            }
            inicio = fim;
            while (*inicio == ' ') ++inicio;
        }
        maisDetalhes = *inicio != 0;
        dica(maisDetalhes || paginaDetalhes ? "↑ ↓: descrição   Enter: ações   Esc: voltar" : "Enter: ações   Esc: voltar");
    }

    void desenhar() {
        switch (tela) {
            case Tela::Fechada: return;
            case Tela::Raiz: desenharRaiz(); return;
            case Tela::Projetos: desenharProjetos(); return;
            case Tela::Detalhes: desenharDetalhes(); return;
            case Tela::Acoes: {
                UI_TELA("apps_acoes");
                cabecalho("Ações do app");
                const auto& app = selecionado();
                const bool oculto = Apps::Catalogo::oculto(app, leitura.config);
                linhaLista(VoltarDetalhes, acaoDetalhe == VoltarDetalhes, Icones::Voltar, "Voltar");
                linhaLista(Visibilidade, acaoDetalhe == Visibilidade, Icones::Instalados, oculto ? "Mostrar" : "Ocultar");
                linhaLista(ApagarDados, acaoDetalhe == ApagarDados, Icones::Cartao, "Apagar dados");
                linhaLista(Remover, acaoDetalhe == Remover, Icones::Excluir, "Remover");
                dica("Enter: selecionar   Esc: voltar");
                return;
            }
            case Tela::ConfirmarRemocao:
                UI_TELA("apps_confirmar_remocao");
                cabecalho("Remover app");
                confirmar(selecionado().nome().c_str(), "Apaga o app e os dados salvos", "Remover", confirmacao.selecionado, true);
                return;
            case Tela::ConfirmarDados:
                UI_TELA("apps_confirmar_dados");
                cabecalho("Apagar dados");
                confirmar(selecionado().nome().c_str(), "Apaga só os dados salvos", "Apagar", confirmacao.selecionado, true);
                return;
            case Tela::ConfirmarConfig:
                UI_TELA("apps_confirmar_config");
                cabecalho("Configuração dos apps");
                confirmar("config.json inválido", "Substituir pelos novos ajustes?", "Substituir", confirmacao.selecionado);
                return;
            case Tela::Ocupada: {
                UI_TELA("apps_operacao_sd");
                cabecalho("Gerenciar apps");
                const auto op = tarefa.estado().operacao();
                centralizar(cancelar ? "Cancelando leitura..." : op == Cartao::Operacao::Excluir ? "Apagando..." :
                            op == Cartao::Operacao::SalvarConfig ? "Salvando ajustes..." : "Lendo apps...", 55, Tema::texto);
                if (!cancelar && op == Cartao::Operacao::Montar) dica("Esc: cancelar");
                return;
            }
            case Tela::Erro:
            case Tela::Mensagem:
                UI_TELA("apps_aviso_gerenciar");
                cabecalho("Gerenciar apps");
                centralizar(mensagem, 55, Tema::texto, Layout::Fonte::destaque);
                dica(tela == Tela::Erro ? "Enter: tentar de novo   Esc: voltar" : "Enter / Esc: voltar");
                return;
        }
    }
}
