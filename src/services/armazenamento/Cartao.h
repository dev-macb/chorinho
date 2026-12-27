#pragma once
#include <core/armazenamento/OrdemSD.h>
#include <core/armazenamento/TransferenciaSD.h>
#include <cstdio>
#include <ctime>
#include <string>

namespace Cartao {
    struct Dados {
        uint64_t total, usado;
        Pasta pasta;
        Entrada entradas[porPagina];
        unsigned quantidade;
        bool mais;
        const Entrada& atual() const { return entradas[pasta.indice()]; }
    };
    const Dados& dados();
    enum class Uso { Livre, Explorador, Gravador, Diagnostico, Perfil, Usb, Apps, Infravermelho };
    // Reserva o volume local até desmontar com o mesmo uso.
    bool montar(Uso uso);
    bool garantirPasta(const char* caminho);
    bool prepararPastaTools(Uso uso);
    bool formatar();
    bool presente();
    bool mesmoVolume(Uso uso);
    // Consulta sem acessar o cartão, segura durante uma operação.
    bool montado();
    void desmontar(Uso uso);
    bool listar();
    bool montarScripts();
    bool montarAudio();
    // Falhas recuperáveis mantêm o editor aberto com um aviso.
    enum class AcaoNome { Renomear, NovaPasta, NovoTexto };
    bool gravarNome(const char* nome, AcaoNome acao, const char*& aviso);
    bool colar(Transferencia& t);
    bool excluir(const char*& aviso);
    bool mover(bool abaixo);
    bool caminhoSelecionado(std::string& caminho);
    FILE* abrirLeitura();
    struct Metadados {
        uint64_t bytes;
        time_t alterado;
    };
    bool metadados(Metadados& arquivo);
    bool entrar();
    bool subir();
}
