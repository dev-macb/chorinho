#include "ui/Desempenho.h"
#include "Diagnostico.h"
#include "services/audio/Microfone.h"
#include "services/audio/Som.h"
#include "services/sistema/Diagnostico.h"
#include "services/sistema/Ajustes.h"
#include "services/conectividade/Conectividade.h"
#include "services/sistema/Energia.h"
#include "services/sistema/Entrada.h"
#include "ui/componentes/Lista.h"
#include <cstdio>

namespace Diagnostico {
    using Menu::Acao;
    using Menu::cabecalho;
    using Menu::dica;
    using Menu::escrever;

    static Estado estado;
    static bool lendo = false;
    static uint32_t ultima, inicioSom;
    static const char* retornoSom = nullptr;
    static bool falhaSom;
    static Energia::Bateria bateria;

    struct Opcao { const char* nome; Icones::Simbolo icone; const char* ajuda; };
    constexpr Opcao opcoes[] = {
        {"Teclado", Icones::Teclado, "Enter: testar teclas   Esc: voltar"},
        {"Tela", Icones::Tela, "Enter: testar pixels   Esc: voltar"},
        {"Áudio", Icones::Audio, "Enter: emitir tom   Esc: voltar"},
        {"Bateria", Icones::Energia, "Esc: voltar"},
        {"Rádios", Icones::Conectividade, "Enter: atualizar   Esc: voltar"},
        {"Memória e SD", Icones::Interno, "Enter: reler discos   Esc: voltar"}
    };
    static_assert(sizeof opcoes / sizeof *opcoes == Total, "Itens de diagnóstico");

    static void consultar() {
        consultarDiscos();
        lendo = consultando();
    }

    void abrir() {
        estado.abrir();
        bateria = Energia::lerBateria();
        ultima = millis();
        retornoSom = nullptr;
        consultar();
    }
    bool aberto() { return estado.aberto; }

    static void painel(unsigned alterados = (1u << Total) - 1);
    static unsigned mascaraItem(Item item) { return 1u << item; }

    bool tratar(Acao acao) {
        if (estado.testando(Teclado) && !Entrada::pressionada('`')) return false;
        const auto anterior = estado.item;
        const bool detalhe = estado.detalhe;
        const auto pedido = estado.aplicar(acao, lendo);
        if (pedido == AcaoTeste::Nenhuma) return false;
        if (estado.item != Audio || !aberto()) {
            pararSom();
            retornoSom = nullptr;
        }
        if (pedido == AcaoTeste::Consultar) consultar();
        if (pedido == AcaoTeste::Som) {
            inicioSom = millis();
            falhaSom = !testarSom();
            retornoSom = !Ajustes::volume.percentual() ? "Volume zero" :
                         falhaSom ? "Falha no som" : "Tom de 880 Hz";
        }
        if (!detalhe && !estado.detalhe && aberto()) {
            painel(mascaraItem(anterior) | mascaraItem(estado.item));
            return false;
        }
        return true;
    }

    static void teclado(uint64_t alteradas = UINT64_MAX);
    static void dadosBateria(bool parcial);

    bool verificar(bool visivel) {
        if (!aberto()) return false;
        unsigned alterados = 0;
        if (lendo && !consultando()) {
            lendo = false;
            alterados |= mascaraItem(Armazenamento);
        }
        const auto agora = millis();
        if (retornoSom && agora - inicioSom >= 1500) {
            retornoSom = nullptr;
            pararSom();
            alterados |= mascaraItem(Audio);
        }
        if (!visivel) return false;
        if (estado.testando(Teclado)) {
            static_assert(Entrada::linhas == Estado::linhas && Entrada::colunas == Estado::colunas,
                          "Matriz do teclado no diagnóstico");
            const auto mapa = Entrada::mapa();
            const auto antes = estado.pressionadas;
            if (estado.teclado(mapa)) {
                UI_PARCIAL();
                M5Cardputer.Display.startWrite();
                teclado(antes ^ estado.pressionadas);
                M5Cardputer.Display.endWrite();
            }
            return false;
        }
        if (estado.detalhe) return false;
        if (agora - ultima >= 2000) {
            ultima = agora;
            const auto atual = Energia::lerBateria();
            if (atual != bateria) {
                bateria = atual;
                dadosBateria(true);
            }
        }
        if (alterados) painel(alterados);
        return false;
    }

    static void tela() {
        auto& lcd = M5Cardputer.Display;
        constexpr uint16_t cores[] = {0xf800, 0x07e0, 0x001f, 0xffff, 0x0000};
        static_assert(sizeof cores / sizeof *cores + 2 == Estado::cores, "Cores do teste");
        if (estado.cor == Estado::cores - 1) {
            // Grade de contraste para verificar linhas e colunas do painel.
            for (int y = 0; y < lcd.height(); y += 15)
                for (int x = 0; x < lcd.width(); x += 15)
                    lcd.fillRect(x,y,15,15,((x+y)/15)%2 ? 0xffff : 0);
        } else if (estado.cor) lcd.fillScreen(cores[estado.cor - 1]);
        else {
            for (int i = 0; i < 5; ++i) lcd.fillRect(10 + i*44, 27, 44, 52, cores[i]);
            for (int i = 0; i < 22; ++i) {
                const int v = i * 255 / 21;
                lcd.fillRect(10 + i*10, 82, 10, 14, lcd.color565(v,v,v));
            }
            lcd.drawRect(9,26,222,71,Tema::secundario);
            escrever("RGB / cinza / contraste",120,102,220,Tema::secundario);
            dica("< > cores   Enter: próxima   Esc: sair");
        }
    }

    static void teclado(uint64_t alteradas) {
        auto& lcd = M5Cardputer.Display;
        for (unsigned i = 0; i < Estado::linhas * Estado::colunas; ++i) {
            const auto bit = uint64_t(1) << i;
            if (!(alteradas & bit)) continue;
            const int x = 9 + 16*(i % Estado::colunas), y = 27 + 16*(i / Estado::colunas);
            if (!i) { escrever("Esc", x+7, y+1, 14, Tema::secundario); continue; }
            if (estado.vistas & bit)
                lcd.fillRoundRect(x,y,13,13,2,estado.pressionadas & bit ? Tema::titulo : Tema::ativo);
            else lcd.drawRoundRect(x,y,13,13,2,Tema::secundario);
        }
        char texto[48];
        snprintf(texto, sizeof texto, "%d de 55 teclas detectadas", __builtin_popcountll(estado.vistas));
        if (alteradas != UINT64_MAX) Menu::limparFaixa(97, 14);
        Menu::centralizar(texto, 97, Tema::texto);
        if (alteradas == UINT64_MAX) dica("Pressione as teclas   Esc: voltar");
    }

    static void bloco(Item item, const char* valor, uint16_t cor = Tema::texto) {
        auto& lcd = M5Cardputer.Display;
        const int x = Layout::Grade::x(item), y = Layout::Grade::y(item);
        const bool foco = estado.item == item;
        const auto& opcao = opcoes[item];
        if (foco) lcd.drawRoundRect(x,y,Layout::Grade::largura,Layout::Grade::altura,4,Tema::destaque);
        Menu::desenharIcone(opcao.icone,x+5,y+7,foco ? Tema::titulo : Tema::secundario);
        Menu::fonte();
        lcd.setTextColor(foco ? Tema::destaque : Tema::secundario);
        lcd.drawString(opcao.nome,x+26,y+2);
        const int largura = lcd.textWidth(valor);
        if (largura > 82) lcd.setTextSize(82.0f / largura, 1);
        lcd.setTextColor(cor);
        lcd.drawString(valor,x+26,y+16);
        lcd.setTextSize(1);
    }

    static void limparBloco(Item item) {
        M5Cardputer.Display.fillRect(Layout::Grade::x(item), Layout::Grade::y(item),
                                    Layout::Grade::largura, Layout::Grade::altura, Tema::fundo);
    }

    static void dadosBateria(bool parcial) {
        UI_PARCIAL();
        char texto[48];
        auto& lcd = M5Cardputer.Display;
        if (parcial) {
            lcd.startWrite();
            lcd.fillRect(136, 0, 100, Layout::cabecalho, Tema::fundo);
            limparBloco(Bateria);
        }
        const bool temTensao = Energia::tensaoValida(bateria.mv);
        if (bateria.valida()) snprintf(texto, sizeof texto, "~%d%%  %d mV", bateria.nivel, bateria.mv);
        else if (temTensao) snprintf(texto, sizeof texto, "%d mV", bateria.mv);
        const auto cor = bateria.temIndicacaoCarga() ? Tema::ativo : Tema::texto;
        escrever(temTensao ? texto : "Bateria N/D", 185, 4, 96,
                 temTensao ? cor : Tema::secundario);
        bloco(Bateria, bateria.temIndicacaoCarga() ? Energia::estadoCarga(bateria.carga) :
                       bateria.usbAtivo ? "USB ativo" : "Sem indicação", cor);
        if (parcial) lcd.endWrite();
    }

    static void painel(unsigned alterados) {
        UI_PARCIAL();
        const bool parcial = alterados != (1u << Total) - 1;
        auto& lcd = M5Cardputer.Display;
        if (parcial) {
            lcd.startWrite();
            for (unsigned i = 0; i < Total; ++i)
                if (alterados & mascaraItem(Item(i))) limparBloco(Item(i));
            Menu::limparRodape();
        }
        char texto[48];
        if (alterados & mascaraItem(Bateria)) dadosBateria(false);
        if (alterados & mascaraItem(Teclado)) {
            const int teclas = __builtin_popcountll(estado.vistas);
            snprintf(texto,sizeof texto,"%d / 55 teclas",teclas);
            bloco(Teclado,texto,teclas == 55 ? Tema::ativo : Tema::texto);
        }
        if (alterados & mascaraItem(Tela)) {
            snprintf(texto,sizeof texto,"%dx%d  %d%%",lcd.width(),lcd.height(),Ajustes::brilho.percentual());
            bloco(Tela,texto);
        }
        if (alterados & mascaraItem(Audio)) {
            const bool som = Som::disponivel();
            const bool mic = Microfone::disponivel();
            snprintf(texto,sizeof texto,"%d%%  Mic %s",Ajustes::volume.percentual(),mic ? "disp." : "N/D");
            bloco(Audio,retornoSom ? retornoSom : som ? texto : "Saída N/D",
                  retornoSom ? (falhaSom ? Tema::perigo : Tema::destaque) : som && mic ? Tema::texto : Tema::perigo);
        }
        if (alterados & mascaraItem(Radios)) {
            const bool wifi = Conectividade::ativo(Conectividade::Radio::Wifi);
            const bool ble = Conectividade::ativo(Conectividade::Radio::Ble);
            bloco(Radios,wifi ? (ble ? "Wi-Fi + BLE" : "Wi-Fi ligado") : ble ? "BLE ligado" : "Desligados",
                  wifi || ble ? Tema::ativo : Tema::texto);
        }
        if (alterados & mascaraItem(Armazenamento)) {
            if (lendo) bloco(Armazenamento,"Lendo...",Tema::destaque);
            else {
                const auto& d = discos();
                const bool interno = d.interno.valido();
                char uso[8], sd[8];
                snprintf(uso,sizeof uso,"%u%%",d.interno.percentual());
                snprintf(sd,sizeof sd,"%u%%",d.sd.percentual());
                snprintf(texto,sizeof texto,"Int %s SD %s",interno ? uso : "--",d.raiz ? sd : "--");
                bloco(Armazenamento,d.falhaTarefa ? "Erro de teste" : texto,
                      interno && d.raiz ? Tema::ativo : Tema::perigo);
            }
        }
        const char* ajuda = opcoes[estado.item].ajuda;
        if (estado.item == Armazenamento && !lendo) {
            const auto& d = discos();
            if (d.falhaTarefa) ajuda = "Falha no teste   Enter: repetir";
            else if (!d.montado) ajuda = "SD indisponível   Enter: repetir";
            else if (!d.raiz) ajuda = "Erro de leitura   Enter: repetir";
            else if (!d.interno.valido()) ajuda = "SPIFFS indisponível   Enter: repetir";
            else ajuda = "Espaço usado   Enter: atualizar";
        }
        dica(lendo ? "Lendo SD... Não remova o cartão" : ajuda);
        if (parcial) lcd.endWrite();
    }

    void desenhar() {
        UI_TELA(estado.testando(Teclado) ? "teste_teclado" : estado.testando(Tela) ? "teste_tela" : "diagnostico");
        if (estado.testando(Tela) && estado.cor) return tela();
        auto& lcd = M5Cardputer.Display;
        lcd.drawFastHLine(0,Layout::cabecalho,lcd.width(),Tema::fundo);
        lcd.drawFastHLine(Layout::margem,Layout::cabecalho,Layout::util,Tema::secundario);
        cabecalho(estado.detalhe ? opcoes[estado.item].nome : "Diagnóstico");
        if (estado.testando(Teclado)) teclado();
        else if (estado.testando(Tela)) tela();
        else painel();
    }
}
