#pragma once

#include <core/interface/Acao.h>
#include "Pasta.h"

namespace Explorador {
    using Menu::Acao;
    enum class Modo { Arquivos, Audio, Scripts, Formatacao };
    enum class Tela {
        Fechada, Lendo, Erro, ConfirmarFormato, Formatado, ErroFormato,
        Resumo, Lista, Acoes, Nome, AvisoTransferencia, ConfirmarExclusao,
        ErroExclusao, Arquivo, Previa, Audio, Interno, EditarTexto
    };

    // A troca de página requer leitura do SD. Dentro da página basta mover o cursor.
    enum class Comando {
        Ignorar, Fechar, Resumo, Subir, Mover, MudarPagina, Entrar,
        VerArquivo, Reproduzir, VerScript, AbrirAcoes, LimparTransferencia
    };

    inline Comando navegarLista(Modo modo, Acao acao, const Cartao::Pasta& pasta,
                                bool mais, bool diretorio, bool pendente) {
        if (acao == Acao::Voltar || (acao == Acao::Confirmar && !pasta.linha)) {
            if (modo == Modo::Scripts) return Comando::Fechar;
            if (pasta.nivel) return Comando::Subir;
            return modo == Modo::Audio ? Comando::Fechar : Comando::Resumo;
        }
        switch (acao) {
            case Acao::Cima:
                return pasta.linha && !pasta.indice() ? Comando::MudarPagina : Comando::Mover;
            case Acao::Baixo:
                return mais && pasta.indice() + 1 == Cartao::porPagina ?
                       Comando::MudarPagina : Comando::Mover;
            case Acao::Confirmar:
                if (modo == Modo::Scripts) return Comando::VerScript;
                if (diretorio) return Comando::Entrar;
                return modo == Modo::Audio ? Comando::Reproduzir : Comando::VerArquivo;
            case Acao::Acoes:
                return modo == Modo::Arquivos ? Comando::AbrirAcoes : Comando::Ignorar;
            case Acao::LimparTransferencia:
                return pendente ? Comando::LimparTransferencia : Comando::Ignorar;
            default: return Comando::Ignorar;
        }
    }

    enum class Previa { Ignorar, Iniciar, Parar, Lista, Arquivo, Anterior, Proxima };

    inline Previa navegarPrevia(Modo modo, Acao acao, bool simulando) {
        const bool enter = acao == Acao::Confirmar;
        const bool voltar = acao == Acao::Voltar;
        if (simulando) return enter || voltar ? Previa::Parar : Previa::Ignorar;
        if (modo == Modo::Scripts && enter) return Previa::Iniciar;
        if (voltar || enter) return modo == Modo::Scripts ? Previa::Lista : Previa::Arquivo;
        if (acao == Acao::Direita || acao == Acao::Baixo) return Previa::Proxima;
        if (acao == Acao::Esquerda || acao == Acao::Cima) return Previa::Anterior;
        return Previa::Ignorar;
    }

    enum class Destino {
        Ignorar, FecharInterno, ConsultarInterno, FecharCartao, Reabrir, Listar,
        Lista, PararAudio, AlternarAudio, AbrirPrevia, AbrirEditor, TrechoAnterior, TrechoSeguinte
    };

    inline Destino navegarTela(Tela tela, Acao acao, bool suportaPrevia = false, bool editavel = false) {
        if (tela == Tela::Arquivo && acao == Acao::Editar && editavel) return Destino::AbrirEditor;
        const bool enter = acao == Acao::Confirmar;
        if (!enter && acao != Acao::Voltar) {
            if (tela == Tela::Arquivo && acao == Acao::Direita) return Destino::TrechoSeguinte;
            if (tela == Tela::Arquivo && acao == Acao::Esquerda) return Destino::TrechoAnterior;
            return Destino::Ignorar;
        }
        switch (tela) {
            case Tela::Interno: return enter ? Destino::ConsultarInterno : Destino::FecharInterno;
            case Tela::AvisoTransferencia:
            case Tela::ErroExclusao: return Destino::Lista;
            case Tela::Formatado:
            case Tela::ErroFormato: return Destino::FecharCartao;
            case Tela::Erro: return enter ? Destino::Reabrir : Destino::FecharCartao;
            case Tela::Resumo: return enter ? Destino::Listar : Destino::FecharCartao;
            case Tela::Audio: return enter ? Destino::AlternarAudio : Destino::PararAudio;
            case Tela::Arquivo: return enter && suportaPrevia ? Destino::AbrirPrevia : Destino::Lista;
            default: return Destino::Ignorar;
        }
    }
}
