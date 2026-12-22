#include "Diagnostico.h"
#include "services/Diagnostico.h"
#include "services/Ajustes.h"
#include "services/Conectividade.h"
#include "services/Energia.h"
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
    static bool estadoLed;
    static Energia::Bateria bateria;

    struct Opcao { const char* nome; Icones::Simbolo icone; const char* ajuda; };
    constexpr Opcao opcoes[] = {
        {"Teclado", Icones::Teclado, "Enter: testar teclas   Esc: voltar"},
        {"Tela", Icones::Tela, "Enter: testar pixels   Esc: voltar"},
        {"Áudio", Icones::Audio, "Enter: emitir tom   Esc: voltar"},
        {"Energia e LED", Icones::Energia, "Enter: LED azul 3 s   Esc: voltar"},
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

    bool tratar(Acao acao) {
        if (estado.testando(Teclado) && !M5Cardputer.Keyboard.isKeyPressed('`')) return false;
        const auto pedido = estado.aplicar(acao, lendo);
        if (pedido == AcaoTeste::Nenhuma) return false;
        if (estado.item != Audio || !aberto()) {
            pararSom();
            retornoSom = nullptr;
        }
        if (pedido == AcaoTeste::Consultar) consultar();
        if (pedido == AcaoTeste::Led) {
            Energia::testarLed(Energia::CorLed::Azul);
            estadoLed = Energia::testandoAzul();
        }
        if (pedido == AcaoTeste::Som) {
            inicioSom = millis();
            falhaSom = !testarSom();
            retornoSom = !Ajustes::volume.percentual() ? "Volume zero" :
                         falhaSom ? "Falha no som" : "Tom de 880 Hz";
        }
        return true;
    }

    bool verificar() {
        if (!aberto()) return false;
        bool mudou = false;
        if (lendo && !consultando()) {
            lendo = false;
            mudou = true;
        }
        if (estadoLed != Energia::testandoAzul()) {
            estadoLed = Energia::testandoAzul();
            mudou = true;
        }
        const auto agora = millis();
        if (retornoSom && agora - inicioSom >= 1500) {
            retornoSom = nullptr;
            pararSom();
            mudou = true;
        }
        if (estado.testando(Teclado)) {
            uint64_t mapa = 0;
            for (auto p : M5Cardputer.Keyboard.keyList())
                if (unsigned(p.y) < Estado::linhas && unsigned(p.x) < Estado::colunas)
                    mapa |= uint64_t(1) << (p.y * Estado::colunas + p.x);
            return estado.teclado(mapa);
        }
        if (estado.detalhe) return false;
        if (agora - ultima >= 2000) {
            ultima = agora;
            bateria = Energia::lerBateria();
            mudou = true;
        }
        return mudou;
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

    static void teclado() {
        auto& lcd = M5Cardputer.Display;
        for (unsigned i = 0; i < Estado::linhas * Estado::colunas; ++i) {
            const auto bit = uint64_t(1) << i;
            const int x = 9 + 16*(i % Estado::colunas), y = 27 + 16*(i / Estado::colunas);
            if (!i) { escrever("Esc", x+7, y+1, 14, Tema::secundario); continue; }
            if (estado.vistas & bit)
                lcd.fillRoundRect(x,y,13,13,2,estado.pressionadas & bit ? Tema::titulo : Tema::ativo);
            else lcd.drawRoundRect(x,y,13,13,2,Tema::secundario);
        }
        char texto[48];
        snprintf(texto, sizeof texto, "%d de 55 teclas detectadas", __builtin_popcountll(estado.vistas));
        escrever(texto,120,97,224,Tema::texto);
        dica("Pressione as teclas   Esc: voltar");
    }

    static void bloco(Item item, const char* valor, uint16_t cor = Tema::texto) {
        auto& lcd = M5Cardputer.Display;
        const int x = 6 + 116 * (item % 2), y = 23 + 33 * (item / 2);
        const bool foco = estado.item == item;
        const auto& opcao = opcoes[item];
        if (foco) lcd.drawRoundRect(x,y,112,31,4,Tema::destaque);
        Menu::desenharIcone(opcao.icone,x+5,y+7,foco ? Tema::titulo : Tema::secundario);
        lcd.setFont(&fonts::efontJA_12_b);
        lcd.setTextSize(1);
        lcd.setTextColor(foco ? Tema::destaque : Tema::secundario);
        lcd.drawString(opcao.nome,x+26,y+2);
        const int largura = lcd.textWidth(valor);
        if (largura > 82) lcd.setTextSize(82.0f / largura, 1);
        lcd.setTextColor(cor);
        lcd.drawString(valor,x+26,y+16);
        lcd.setTextSize(1);
    }

    static void painel() {
        char texto[48];
        if (bateria.valida()) snprintf(texto,sizeof texto,"%d%%  %d mV",bateria.nivel,bateria.mv);
        escrever(bateria.valida() ? texto : "Bateria N/D",185,4,96,
                 Energia::indicadorVerde() ? Tema::ativo : Tema::texto);
        const int teclas = __builtin_popcountll(estado.vistas);
        snprintf(texto,sizeof texto,"%d / 55 teclas",teclas);
        bloco(Teclado,texto,teclas == 55 ? Tema::ativo : Tema::texto);
        auto& lcd = M5Cardputer.Display;
        snprintf(texto,sizeof texto,"%dx%d  %d%%",lcd.width(),lcd.height(),Ajustes::brilho.percentual());
        bloco(Tela,texto);
        const bool som = M5Cardputer.Speaker.isEnabled();
        const bool mic = M5Cardputer.Mic.isEnabled();
        snprintf(texto,sizeof texto,"%d%%  Mic %s",Ajustes::volume.percentual(),mic ? "disp." : "N/D");
        bloco(Audio,retornoSom ? retornoSom : som ? texto : "Saída N/D",
              retornoSom ? (falhaSom ? Tema::perigo : Tema::destaque) : som && mic ? Tema::texto : Tema::perigo);
        const bool ledAzul = Energia::testandoAzul();
        bloco(EnergiaLed,ledAzul ? "Teste azul" : Energia::indicadorVerde() ? Energia::estadoCarga() : "Sem indicação",
              ledAzul ? Tema::destaque : Energia::indicadorVerde() ? Tema::ativo : Tema::texto);
        const bool wifi = Conectividade::ativo(Conectividade::Radio::Wifi);
        const bool ble = Conectividade::ativo(Conectividade::Radio::Ble);
        bloco(Radios,wifi ? (ble ? "Wi-Fi + BLE" : "Wi-Fi ligado") : ble ? "BLE ligado" : "Desligados",
              wifi || ble ? Tema::ativo : Tema::texto);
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
    }

    void desenhar() {
        if (estado.testando(Tela) && estado.cor) return tela();
        auto& lcd = M5Cardputer.Display;
        lcd.drawFastHLine(0,20,lcd.width(),Tema::fundo);
        lcd.drawFastHLine(8,20,224,Tema::secundario);
        cabecalho(estado.detalhe ? opcoes[estado.item].nome : "Diagnóstico");
        if (estado.testando(Teclado)) teclado();
        else if (estado.testando(Tela)) tela();
        else painel();
    }
}
