#include "SessaoExplorador.h"
#include "Visualizador.h"
#include "config/Preferencias.h"

namespace Explorador {
    using namespace Menu;

    bool SessaoExplorador::iniciarLeitura(bool (*executar)(), Tela destino, Operacao op) {
        if (tarefa.ocupada()) return false;
        if (!tarefa.iniciar(op, executar, millis())) {
            if (op == Operacao::SalvarTexto) avisoSalvarTexto = "Não foi possível iniciar a gravação";
            else falha();
            return true;
        }
        destinoLeitura = destino;
        tela = Tela::Lendo;
        return tarefa.estado().exibir() || (modo == Modo::Scripts && mostrarLeiturasScripts);
    }

    bool SessaoExplorador::colar() { return Cartao::colar(instancia.transferencia); }

    bool SessaoExplorador::iniciarColagem() {
        transferencia.iniciar();
        return iniciarLeitura(colar, Tela::Lista, Operacao::Transferir);
    }

    void SessaoExplorador::editarNome(const char* nome, bool arquivo) {
        campo.abrir(nome);
        const char* ponto = strrchr(nome, '.');
        if (arquivo && ponto && ponto != nome)
            while (campo.entrada.cursor() > size_t(ponto - nome)) campo.entrada.esquerda();
        avisoNome = nullptr;
        tela = Tela::Nome;
    }

    bool SessaoExplorador::excluir() {
        const auto& sd = Cartao::dados();
        instancia.afetaOrigem = instancia.transferencia.afetada(sd.pasta.caminho, sd.atual().nome);
        return Cartao::excluir(instancia.avisoExclusao);
    }

    bool SessaoExplorador::gravarNome() {
        const auto& sd = Cartao::dados();
        instancia.afetaOrigem = instancia.acoes.atual() == Cartao::Acoes::Renomear &&
                      strcmp(instancia.campo.entrada.texto(), sd.atual().nome) &&
                      instancia.transferencia.afetada(sd.pasta.caminho, sd.atual().nome);
        using Nome = Cartao::AcaoNome;
        const auto item = instancia.acoes.atual();
        const auto acao = item == Cartao::Acoes::NovoTexto ? Nome::NovoTexto :
                          item == Cartao::Acoes::NovaPasta ? Nome::NovaPasta : Nome::Renomear;
        return Cartao::gravarNome(instancia.campo.entrada.texto(), acao, instancia.avisoNome);
    }

    bool SessaoExplorador::editando() const { return tela == Tela::Nome || tela == Tela::EditarTexto; }

    bool SessaoExplorador::editar() {
        if (tela == Tela::EditarTexto) return editarTexto();
        if (tela != Tela::Nome) return false;
        using Campo = CampoTexto<255>;
        switch (campo.ler()) {
            case Campo::Nenhum: return false;
            case Campo::Cancelar: tela = Tela::Acoes; break;
            case Campo::Limite: avisoNome = "Nome muito longo"; break;
            case Campo::Alterado: avisoNome = nullptr; break;
            case Campo::Confirmar:
                avisoNome = nullptr;
                if (acoes.atual() == Cartao::Acoes::Colar) {
                    avisoNome = Cartao::erroNome(campo.entrada.texto(), Cartao::dados().pasta, false);
                    if (avisoNome) break;
                    strcpy(transferencia.nome, campo.entrada.texto());
                    return iniciarColagem();
                }
                return iniciarLeitura(gravarNome, Tela::Lista, Operacao::SalvarNome);
        }
        if (tela != Tela::Nome) return true;
        vista().atualizarNome();
        return false;
    }

    void SessaoExplorador::concluirLeitura(Operacao op) {
        tela = destinoLeitura;
        if (tela == Tela::EditarTexto) teclasEditor = Entrada::mapa();
        if (op == Operacao::SalvarTexto) fecharEditor();
        if (op == Operacao::Transferir) {
            using T = Cartao::Transferencia;
            if (transferencia.resultado == T::Conflito) {
                editarNome(transferencia.nome, true);
                avisoNome = "Nome em uso. Escolha outro.";
            } else if (transferencia.resultado != T::Sucesso) tela = Tela::AvisoTransferencia;
        } else if (op == Operacao::SalvarNome) {
            if (avisoNome) tela = Tela::Nome;
            else if (afetaOrigem) transferencia.limpar();
        } else if (op == Operacao::Excluir) {
            if (avisoExclusao) tela = Tela::ErroExclusao;
            else if (afetaOrigem) transferencia.limpar();
        }
        consulta = millis();
    }

    bool SessaoExplorador::atualizarLeitura(bool visivel) {
        using Cartao::Situacao;
        const auto agora = millis();
        const auto op = tarefa.estado().operacao();
        const auto tempo = tarefa.estado().decorrido(agora);
        if (visivel && op == Operacao::Transferir &&
            IndicadorSD::aguardarTransferencia(tempo, transferencia.mover, transferencia.progresso.load()))
            return false;

        const auto resultado = tarefa.consultar(agora, Config::atual().leituraMs);
        if (resultado == Situacao::Exibir) return modo != Modo::Scripts || !mostrarLeiturasScripts;
        if (resultado == Situacao::Aguardar) {
            if (visivel && op != Operacao::Transferir) IndicadorSD::animar(tempo);
            return false;
        }
        IndicadorSD::finalizar();
        if (resultado == Situacao::Cancelada) {
            Visualizador::liberar();
            Cartao::desmontar(Cartao::Uso::Explorador);
            tela = Tela::Fechada;
        } else if (resultado == Situacao::Sucesso) concluirLeitura(op);
        else if (op == Operacao::SalvarTexto) {
            tela = Tela::EditarTexto;
            teclasEditor = Entrada::mapa();
        } else {
            falha();
            if (op == Operacao::Formatar) tela = Tela::ErroFormato;
        }
        return true;
    }

    bool SessaoExplorador::tratarAcoes(Acao acao) {
        const auto& sd = Cartao::dados();
        const bool voltar = acao == Acao::Voltar;
        const bool enter = acao == Acao::Confirmar;
        using A = Cartao::Acoes;
        if (voltar || (enter && acoes.atual() == A::Voltar)) tela = Tela::Lista;
        else if (acao == Acao::Cima || acao == Acao::Baixo) {
            const auto antes = acoes.linha;
            acoes.mover(acao == Acao::Baixo);
            return vista().atualizarSelecao(antes);
        } else if (!enter || !A::disponivel(acoes.atual(), sd.atual().diretorio, transferencia.pendente()))
            return false;
        else if (acoes.atual() == A::Copiar || acoes.atual() == A::Mover) {
            if (!transferencia.selecionar(sd.pasta.caminho, sd.atual().nome, acoes.atual() == A::Mover))
                return false;
            tela = Tela::Lista;
        } else if (acoes.atual() == A::Colar) {
            avisoNome = Cartao::erroNome(transferencia.nome, sd.pasta, false);
            if (!avisoNome) return iniciarColagem();
            editarNome(transferencia.nome, true);
            avisoNome = "Escolha outro nome";
        } else if (acoes.atual() == A::Excluir) {
            confirmacao = {};
            inicioDica = millis();
            tela = Tela::ConfirmarExclusao;
        } else if (acoes.atual() == A::NovoTexto) {
            editarNome("nota.txt", true);
        } else {
            const bool renomear = acoes.atual() == A::Renomear;
            editarNome(renomear ? sd.atual().nome : "", renomear && !sd.atual().diretorio);
        }
        return true;
    }

    bool SessaoExplorador::tratarConfirmacao(Acao acao) {
        const bool exclusao = tela == Tela::ConfirmarExclusao;
        using Resultado = Cartao::Confirmacao::Resultado;
        const bool antes = confirmacao.selecionado;
        const auto resultado = confirmacao.aplicar(acao);
        if (resultado == Resultado::Aguardar) {
            if (antes != confirmacao.selecionado) vista().atualizarConfirmacao();
            return false;
        }
        if (resultado == Resultado::Confirmar) {
            if (exclusao) return iniciarLeitura(excluir, Tela::Lista, Operacao::Excluir);
            transferencia.limpar();
            return iniciarLeitura(Cartao::formatar, Tela::Formatado, Operacao::Formatar);
        }
        if (resultado == Resultado::Cancelar) {
            if (exclusao) tela = Tela::Acoes;
            else {
                Cartao::desmontar(Cartao::Uso::Explorador);
                tela = Tela::Fechada;
            }
        }
        return true;
    }

    void SessaoExplorador::cancelarLeitura() {
        if (tarefa.estado().operacao() == Operacao::Transferir) transferencia.cancelar();
        else tarefa.cancelarLeitura();
    }
}
