#include "Visualizador.h"
#include "services/Cartao.h"
#include "ui/componentes/Lista.h"
#include <core/Leitor.h>

namespace Visualizador {
    using namespace Leitor;
    static M5Canvas imagem;
    static Pagina pagina;
    static long inicio[maxPaginas];
    static unsigned indice;
    static uint64_t bytes;
    static const char* erro;

    static Formato tipo() { return formato(Cartao::dados().atual().nome); }
    bool suportado() { return tipo() != Formato::Desconhecido; }
    void liberar() { imagem.deleteSprite(); }

    void iniciar(uint64_t tamanho) {
        bytes = tamanho;
        indice = 0;
        inicio[0] = 0;
    }

    bool mover(bool avancar) {
        if (tipo() != Formato::Texto || !bytes) return false;
        if (avancar) {
            if (erro || pagina.fim || indice + 1 >= maxPaginas) return false;
            inicio[++indice] = pagina.proxima;
        } else if (indice) --indice;
        else return false;
        return true;
    }

    static bool decodificar(FILE* f) {
        if (tipo() == Formato::Bmp) {
            uint8_t cabecalho[30];
            if (fread(cabecalho, 1, sizeof cabecalho, f) != sizeof cabecalho ||
                !bmpCompativel(cabecalho) || fseek(f, 0, SEEK_SET)) return false;
        }
        imagem.setColorDepth(8);
        if (!imagem.createSprite(224, 96)) return false;
        imagem.fillScreen(Tema::fundo);
        lgfx::DataWrapperT<FILE> dados(f);
        dados.need_transaction = false;
        constexpr auto centro = lgfx::datum_t::middle_center;
        switch (tipo()) {
            case Formato::Jpeg: return imagem.drawJpg(&dados, 0, 0, 224, 96, 0, 0, 0, 0, centro);
            case Formato::Png: return imagem.drawPng(&dados, 0, 0, 224, 96, 0, 0, 0, 0, centro);
            case Formato::Bmp: return imagem.drawBmp(&dados, 0, 0, 224, 96, 0, 0, 0, 0, centro);
            default: return false;
        }
    }

    bool carregar() {
        erro = nullptr;
        if (!Cartao::presente()) return false;
        if (!bytes) erro = "Arquivo vazio";
        else if (tipo() != Formato::Texto && bytes > 2 * 1024 * 1024) erro = "Imagem acima de 2 MiB";
        if (erro) return true;
        FILE* f = Cartao::abrirLeitura();
        if (!f) erro = "Erro ao abrir arquivo";
        else {
            if (tipo() == Formato::Texto) {
                if (!lerPagina(f, inicio[indice], pagina)) erro = "Texto inválido ou ilegível";
            } else if (!decodificar(f)) erro = "Imagem não suportada";
            if (ferror(f)) erro = "Falha na leitura";
            fclose(f);
        }
        return !erro || Cartao::presente();
    }

    void desenhar() {
        using namespace Menu;
        auto& lcd = M5Cardputer.Display;
        cabecalho("");
        const bool texto = tipo() == Formato::Texto;
        nomeLimitado(Cartao::dados().atual().nome, 8, 2, texto ? 175 : 224);
        if (texto) {
            char pos[12];
            snprintf(pos, sizeof pos, "P. %u", indice + 1);
            escrever(pos, 209, 4, 46, Tema::secundario);
        }
        if (erro) escrever(erro, 120, 60, 224, Tema::titulo, 1.25f);
        else if (texto) {
            lcd.setFont(&fonts::efontJA_12);
            lcd.setTextSize(1);
            lcd.setTextColor(Tema::texto);
            for (unsigned i = 0; i < linhas; ++i)
                lcd.drawString(pagina.texto[i], 8, 24 + 14 * i);
        } else imagem.pushSprite(&lcd, 8, 23);
        if (!texto || !bytes || (erro && !indice)) dica("Enter / Esc: voltar");
        else if (erro || pagina.fim || indice + 1 == maxPaginas)
            dica(!erro && !pagina.fim ? "Limite da prévia   Esc: voltar" :
                 indice ? "< anterior   Esc: voltar" : "Enter / Esc: voltar");
        else dica("< > páginas   Esc: voltar");
    }
}
