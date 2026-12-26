#include "ui/Desempenho.h"
#include "Visualizador.h"
#include "services/armazenamento/Cartao.h"
#include "ui/componentes/DesenhoIcone.h"
#include "ui/componentes/Lista.h"
#include <core/armazenamento/Leitor.h>
#include <core/teclado/Simulacao.h>
#include "services/sistema/Energia.h"

namespace Visualizador {
    using namespace Leitor;
    static M5Canvas imagem;
    static Pagina pagina;
    static long inicio[maxPaginas];
    static unsigned indice;
    static uint64_t bytes;
    static const char* erro;

    static bool script;
    static Simulacao::Destaque destaque;

    static Formato tipo() { return script ? Formato::Texto : formato(Cartao::dados().atual().nome); }
    bool suportado() { return tipo() != Formato::Desconhecido; }
    bool simulando() { return destaque.ativo; }

    void pararSimulacao() {
        destaque.ativo = false;
        Energia::indicarSimulacao(false);
    }

    void liberar() {
        pararSimulacao();
        script = false;
        imagem.deleteSprite();
    }

    void iniciar(uint64_t tamanho, bool local) {
        script = local;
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
        if (!imagem.createSprite(Layout::util, Layout::Previa::altura)) return false;
        imagem.fillScreen(Tema::fundo);
        lgfx::DataWrapperT<FILE> dados(f);
        dados.need_transaction = false;
        constexpr auto centro = lgfx::datum_t::middle_center;
        switch (tipo()) {
            case Formato::Jpeg: return imagem.drawJpg(&dados, 0, 0, Layout::util, Layout::Previa::altura, 0, 0, 0, 0, centro);
            case Formato::Png: return imagem.drawPng(&dados, 0, 0, Layout::util, Layout::Previa::altura, 0, 0, 0, 0, centro);
            case Formato::Bmp: return imagem.drawBmp(&dados, 0, 0, Layout::util, Layout::Previa::altura, 0, 0, 0, 0, centro);
            default: return false;
        }
    }

    bool carregar() {
        erro = nullptr;
        if (!Cartao::presente()) {
            erro = "Cartão indisponível";
            return false;
        }
        if (!bytes) erro = "Arquivo vazio";
        else if (tipo() != Formato::Texto && bytes > 2 * 1024 * 1024) erro = "Imagem acima de 2 MiB";
        if (erro) return true;
        FILE* f = Cartao::abrirLeitura();
        if (!f) erro = "Erro ao abrir arquivo";
        else {
            if (tipo() == Formato::Texto) {
                if (!lerPagina(f, inicio[indice], pagina)) erro = "Texto inválido ou ilegível";
                else if (script && !pagina.usadas) erro = "Arquivo vazio";
            } else if (!decodificar(f)) erro = "Imagem não suportada";
            if (ferror(f)) erro = "Falha na leitura";
            fclose(f);
        }
        return !erro || Cartao::presente();
    }

    bool iniciarSimulacao() {
        if (!script || erro) return false;
        indice = 0;
        if (!carregar() || erro) return false;
        destaque.iniciar(millis());
        Energia::indicarSimulacao(true);
        return true;
    }

    static void desenharLinha(unsigned i) {
        auto& lcd = M5Cardputer.Display;
        const int y = Layout::Previa::topo + 1 + Layout::Previa::linha * i;
        const bool atual = simulando() && destaque.linha == i;
        if (atual) lcd.fillRoundRect(4, y - 1, Layout::largura - 8, Layout::Previa::linha, Layout::raio, Tema::destaque);
        Menu::fonte(Layout::Fonte::normal, true);
        lcd.setTextColor(atual ? Tema::fundo : Tema::texto);
        lcd.drawString(pagina.texto[i], Layout::margem, y);
    }

    bool atualizarSimulacao(bool visivel) {
        if (!destaque.avancar(millis())) return false;
        if (destaque.linha >= pagina.usadas) {
            if (!mover(true) || !carregar() || erro) pararSimulacao();
            else destaque.iniciar(millis());
            return true;
        }
        if (!visivel) return false;
        UI_PARCIAL();
        auto& lcd = M5Cardputer.Display;
        lcd.startWrite();
        const unsigned anterior = destaque.linha - 1;
        Menu::limparFaixa(Layout::Previa::topo + Layout::Previa::linha * anterior, Layout::Previa::linha);
        desenharLinha(anterior);
        desenharLinha(destaque.linha);
        lcd.endWrite();
        return false;
    }

    void desenhar(bool mostrarUsb) {
        using namespace Menu;
        auto& lcd = M5Cardputer.Display;
        cabecalho("");
        const bool texto = tipo() == Formato::Texto;
        UI_TELA(script ? (simulando() ? "simulacao" : "previa_script") : texto ? "previa_texto" : "previa_imagem");
        const int espacoUsb = mostrarUsb ? 18 : 0;
        if (mostrarUsb)
            desenharIcone(Icones::Usb, Layout::margem, 2, simulando() ? Tema::titulo : Tema::destaque);
        nomeLimitado(Cartao::dados().atual().nome, Layout::margem + espacoUsb, 2,
                      (texto ? 175 : Layout::util) - espacoUsb);
        if (texto) {
            char pos[12];
            snprintf(pos, sizeof pos, "P. %u", indice + 1);
            escrever(pos, 209, 4, 46, Tema::secundario);
        }
        if (erro) Menu::centralizar(erro, 60, Tema::titulo, Layout::Fonte::titulo);
        else if (texto) {
            for (unsigned i = 0; i < linhas; ++i) desenharLinha(i);
        } else imagem.pushSprite(&lcd, Layout::margem, Layout::Previa::topo);
        if (script) {
            if (simulando()) dica("Simulação local   Enter/Esc: parar");
            else if (erro) dica("Esc: voltar");
            else if (!pagina.fim && indice + 1 == maxPaginas) dica("Limite da prévia   Esc: voltar");
            else dica("< > pág.  Enter: iniciar  Esc: voltar");
            return;
        }
        if (!texto || !bytes || (erro && !indice)) dica("Enter / Esc: voltar");
        else if (erro || pagina.fim || indice + 1 == maxPaginas)
            dica(!erro && !pagina.fim ? "Limite da prévia   Esc: voltar" :
                 indice ? "< anterior   Esc: voltar" : "Enter / Esc: voltar");
        else dica("< > páginas   Esc: voltar");
    }
}
