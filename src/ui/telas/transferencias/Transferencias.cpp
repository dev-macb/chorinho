#include "Transferencias.h"
#include "services/armazenamento/DiscoUsb.h"
#include "services/armazenamento/TarefaSD.h"
#include "ui/componentes/Texto.h"
#include "ui/Desempenho.h"
#include <atomic>

namespace Transferencias {
    enum class Tela { Fechada, Preparando, Unidade, Encerrar, Ejetada, Falha, FalhaAoSincronizar };
    static Tela tela;
    static bool usb;
    static std::atomic<bool> preparada;

    static void preparar(void*) { preparada = DiscoUsb::abrir(); }

    bool aberta() { return tela != Tela::Fechada; }

    void abrir() {
        preparada = false;
        tela = !Cartao::operando() && Cartao::executarEmSegundoPlano<preparar>("discoUSB")
                   ? Tela::Preparando : Tela::Falha;
    }

    bool atualizar() {
        if (tela == Tela::Preparando && !Cartao::operando()) {
            usb = DiscoUsb::conectado();
            tela = preparada ? Tela::Unidade : Tela::Falha;
            return true;
        }
        if (tela != Tela::Unidade && tela != Tela::Encerrar) return false;
        if (!DiscoUsb::ativo()) {
            tela = Tela::Ejetada;
            return true;
        }
        const bool conectou = DiscoUsb::conectado();
        if (usb == conectou) return false;
        usb = conectou;
        return tela == Tela::Unidade;
    }

    bool tratar(Menu::Acao acao) {
        using Menu::Acao;
        switch (tela) {
            case Tela::Unidade:
                if (acao != Acao::Voltar) return false;
                tela = Tela::Encerrar;
                return true;
            case Tela::Encerrar:
                if (acao == Acao::Voltar) tela = Tela::Unidade;
                else if (acao == Acao::Confirmar)
                    tela = DiscoUsb::fechar() ? Tela::Fechada : Tela::FalhaAoSincronizar;
                else return false;
                return true;
            case Tela::Falha:
                if (acao == Acao::Confirmar) {
                    abrir();
                    return true;
                }
                break;
            case Tela::Ejetada:
            case Tela::FalhaAoSincronizar:
                break;
            default:
                return false;
        }
        if (acao != Acao::Voltar && !(acao == Acao::Confirmar && tela != Tela::Falha)) return false;
        tela = Tela::Fechada;
        return true;
    }

    void desenhar() {
        UI_TELA("transferencias_usb");
        Menu::cabecalho("Transferências");
        const char* titulo = "";
        const char* mensagem = "";
        const char* rodape = "";
        switch (tela) {
            case Tela::Preparando:
                titulo = "Preparando cartão SD...";
                break;
            case Tela::Unidade:
                titulo = usb ? "Cartão SD compartilhado" : "Conecte um cabo USB de dados";
                mensagem = usb ? "Abra a unidade no computador" : "O cartão aparecerá como unidade";
                rodape = "Esc: encerrar";
                break;
            case Tela::Encerrar:
                titulo = "Ejetou ou desmontou a unidade?";
                mensagem = "Faça isso no computador primeiro.";
                rodape = "Esc: cancelar   Enter: encerrar";
                break;
            case Tela::Ejetada:
                titulo = "Cartão ejetado";
                mensagem = "O cartão está disponível no Chorinho.";
                rodape = "Enter / Esc: voltar";
                break;
            case Tela::Falha:
                titulo = "Não foi possível abrir o cartão";
                mensagem = "Verifique se o microSD está inserido.";
                rodape = "Esc: voltar   Enter: tentar novamente";
                break;
            case Tela::FalhaAoSincronizar:
                titulo = "Falha ao sincronizar o cartão";
                mensagem = "Confira o cartão e os arquivos.";
                rodape = "Enter / Esc: voltar";
                break;
            case Tela::Fechada:
                return;
        }
        Menu::centralizar(titulo, 49, Tema::texto);
        Menu::centralizar(mensagem, 72, Tema::secundario);
        Menu::dica(rodape);
    }
}
