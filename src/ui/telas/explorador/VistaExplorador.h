#pragma once
#include <core/armazenamento/NavegacaoExplorador.h>
#include <core/armazenamento/AcoesSD.h>
#include <core/armazenamento/OperacaoSD.h>
#include "ui/componentes/CampoTexto.h"
#include "services/armazenamento/Cartao.h"
#include "services/armazenamento/Interno.h"

namespace Explorador {
    // Construída somente quando a tarefa do cartão não está alterando os dados.
    struct Vista {
        Tela tela;
        Modo modo;
        const Cartao::Dados& sd;
        const Cartao::Acoes& acoes;
        const Cartao::Transferencia& transferencia;
        const Interno::Consulta& interno;
        const Cartao::Metadados& arquivo;
        const Menu::CampoTexto<255>& campo;
        const char* avisoNome;
        const char* avisoExclusao;
        unsigned paginaNome;
        bool selecionado;
        uint32_t inicioExclusao;
        bool previaBadUsb;

        void desenhar() const;
        void atualizarDica() const;
        bool atualizarSelecao(unsigned antes) const;
        void atualizarConfirmacao() const;
        void atualizarAudio() const;
        void atualizarNome() const;
        const char* trechoNome(unsigned pagina) const;

    private:
        void textoDeslizante(bool preparar) const;
        void lista(Menu::Linhas linhas = {}) const;
        void menuAcoes(Menu::Linhas linhas = {}) const;
        void tempoAudio() const;
        void nome() const;
        void detalhes() const;
    };

    namespace IndicadorSD {
        void desenhar(Modo modo, Cartao::Operacao op, bool mover, int progresso, uint32_t tempo);
        bool aguardarTransferencia(uint32_t tempo, bool mover, int progresso);
        void animar(uint32_t tempo);
        void finalizar();
    }
}
