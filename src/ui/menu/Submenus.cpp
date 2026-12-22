#include <config/Firmware.h>
#include "Submenus.h"
#include "ui/componentes/Confirmacao.h"
#include "ui/componentes/Lista.h"
#include "services/Ajustes.h"
#include "services/Energia.h"
#include <cstdio>

namespace Menu {
    void desenharSubmenu(const Estado& estado, const Sistema& sistema, bool emConectividade, size_t linhaRadio) {
        const bool emSistema = sistema.fase() != Sistema::Fase::Fechado;
        if (estado.emUsb()) {
            constexpr Icones::Simbolo usb[] = {Icones::Voltar, Icones::Teclado, Icones::BadUsb};
            cabecalho("USB");
            for (size_t i = 0; i < estado.total(); ++i)
                linhaLista(i, estado.linha() == i, usb[i], itensUsb[i]);
            dica(estado.tecladoUsbSelecionado() ? "Enter: usar teclado USB" :
                 estado.badUsbSelecionado() ? "Enter: simulação local" : "Enter / Esc: voltar");
            return;
        }
        constexpr const char* redes[] = {"Voltar", "Wi-Fi", "Bluetooth"};
        constexpr Icones::Simbolo iconesRede[] = {Icones::Voltar, Icones::Wifi, Icones::Bluetooth};
        constexpr const char* opcoes[][Sistema::itensArmazenamento] = {
            {"Voltar", "Reiniciar", "Data e Hora", "Armazenamento"},
            {"Voltar", "Ler do SD", "Salvar no SD", "Restaurar padrões", "Formatar cartão SD"}
        };
        constexpr Icones::Simbolo simbolos[][Sistema::itensArmazenamento] = {
            {Icones::Voltar, Icones::Energia, Icones::Relogio, Icones::Interno},
            {Icones::Voltar, Icones::Carregar, Icones::Salvar, Icones::Sistema, Icones::Cartao}
        };
        const bool armazenamento = sistema.emArmazenamento();
        cabecalho(emConectividade ? "Conectividade" : armazenamento ? "Armazenamento" : emSistema ? "Sistema" : nomes[estado.categoria()]);
        if (sistema.fase() == Sistema::Fase::Ocupado) {
            escrever(sistema.pedido() == Sistema::Pedido::Exportar ? "Salvando no SD..." : "Lendo do SD...", 120, 56, 224, Tema::texto, 1.5f);
            dica("Não remova o cartão");
            return;
        }
        if (sistema.fase() == Sistema::Fase::Erro || sistema.fase() == Sistema::Fase::Sucesso) {
            escrever(sistema.mensagem(), 120, 56, 224,
                     sistema.fase() == Sistema::Fase::Erro ? Tema::perigo : Tema::ativo, 1.5f);
            dica("Enter / Esc: voltar");
            return;
        }
        if (sistema.fase() == Sistema::Fase::Confirmacao) {
            const bool sim = sistema.confirma();
            switch (sistema.pedido()) {
                case Sistema::Pedido::Reiniciar:
                    confirmar("Reiniciar agora?", "Mantém os ajustes salvos.", "Reiniciar", sim);
                    break;
                case Sistema::Pedido::Restaurar:
                    confirmar("Restaurar padrões?", "Apaga os ajustes e reinicia.", "Restaurar", sim, true);
                    break;
                case Sistema::Pedido::Exportar:
                    confirmar("Salvar no SD?", "Substitui /chorinho.json no cartão.", "Salvar", sim);
                    break;
                case Sistema::Pedido::Importar:
                    confirmar("Ler do SD?", "Substitui os ajustes e reinicia.", "Importar", sim);
                    break;
                default: break;
            }
            return;
        }
        const size_t atual = emConectividade ? linhaRadio : emSistema ? sistema.linha() : estado.linha();
        const size_t total = emConectividade ? 3 : emSistema ? sistema.quantidade() : estado.total();
        const size_t inicio = inicioLista(atual);
        for (size_t i = inicio; i < total && i < inicio + linhasVisiveis; ++i) {
            const auto simbolo = emConectividade ? iconesRede[i] : emSistema ? simbolos[armazenamento][i] : Icones::submenus[estado.categoria()][i];
            const auto nome = emConectividade ? redes[i] : emSistema ? opcoes[armazenamento][i] : itens[estado.categoria()][i];
            const bool radio = emConectividade && i > 0;
            const bool ligado = radio && Conectividade::ativo(radios[i - 1]);
            const char* status = radio ? (ligado ? "Ligado" : "Desligado") : nullptr;
            linhaLista(i - inicio, i == atual, simbolo, nome, status, ligado);
        }
        rolagemLista(inicio, total);
        if (!atual) dica("Enter / Esc: voltar");
        else if (emConectividade) dica(Conectividade::aviso(radios[atual - 1]));
        else if (armazenamento && sistema.pedido() == Sistema::Pedido::PrepararFormato) dica("Enter: revisar formatação");
        else if (armazenamento) dica("Enter: selecionar   Esc: voltar");
        else if (emSistema && atual == Sistema::linhaArmazenamento) dica("Enter: abrir armazenamento");
        else if (emSistema && atual == Sistema::linhaDataHora) dica("Enter: ajustar data e hora");
        else if (emSistema) dica("Enter: selecionar   Esc: voltar");
        else if (estado.usbSelecionado()) dica("Enter: abrir USB");
        else if (estado.relogioSelecionado()) dica("Enter: abrir relógio");
        else if (estado.reprodutorSelecionado()) dica("Enter: escolher áudio no SD");
        else if (estado.gravadorSelecionado()) dica("Enter: abrir microfone");
        else if (estado.diagnosticoSelecionado()) dica("Enter: testar componentes");
        else if (estado.conectividadeSelecionada()) dica("Enter: configurar rádios");
        else if (estado.sistemaSelecionado()) dica("Enter: abrir sistema");
        else if (estado.internoSelecionado()) dica("Enter: consultar espaço");
        else if (estado.cartaoSelecionado()) dica("Enter: consultar cartão");
        else if (estado.telaSelecionada()) dica("Enter: ajustar brilho");
        else if (estado.audioSelecionado()) dica("Enter: ajustar volume");
        else if (estado.energiaSelecionada()) dica("Enter: bateria e tela");
        else if (estado.sobreSelecionado()) dica("Enter: informações");
        else dica("Em desenvolvimento");
    }

    void desenharBateria() {
        auto& tela = M5Cardputer.Display;
        const auto bateria = Energia::lerBateria();
        tela.fillRect(92, 0, 148, 20, Tema::fundo);
        if (Energia::indicadorVerde()) escrever(Energia::estadoCarga(), 166, 4, 140, Tema::ativo);
        tela.fillRect(0, 22, tela.width(), 29, Tema::fundo);
        if (!bateria.valida()) {
            escrever("Bateria indisponível", 120, 29, 224, Tema::texto, 1.25f);
            return;
        }
        char info[32];
        snprintf(info, sizeof(info), "%d%%    %d mV", bateria.nivel, bateria.mv);
        escrever(info, 120, 24, 224, Tema::texto, 2.0f);
    }

    void desenharEnergia(bool erroAoSalvar) {
        auto& tela = M5Cardputer.Display;
        cabecalho("Energia");
        desenharBateria();
        escrever("Apagar tela após", 120, 52, 220, Tema::texto);
        tela.drawRoundRect(38, 67, 164, 29, 4, Tema::destaque);
        escrever("<", 54, 72, 16, Tema::titulo, 1.5f);
        escrever(Energia::tempo.valor().nome, 120, 72, 110, Tema::destaque, 1.5f);
        escrever(">", 186, 72, 16, Tema::titulo, 1.5f);
        if (erroAoSalvar) escrever("Falha ao salvar", 120, 99, 224, Tema::titulo);
        else if (Energia::testandoAzul()) escrever("Teste do LED azul", 120, 101, 224, Tema::destaque);
        else if (Energia::testandoLed()) escrever("Teste do LED verde", 120, 101, 224, Tema::ativo);
        else escrever("L: testar LED", 120, 101, 224, Tema::secundario);
        dica("Enter: salvar   Esc: cancelar");
    }

    void desenharRelogio(const Relogio::Edicao& r, bool erro) {
        cabecalho("Data e Hora");
        auto campo = [&](int indice, int valor, int x, int y, float escala) {
            char texto[12];
            snprintf(texto, sizeof texto, "%02d", valor);
            escrever(texto, x, y, 52, indice == r.campo ? Tema::destaque : Tema::texto, escala);
        };
        campo(0, r.hora, 90, 26, 3);
        escrever(":", 120, 26, 16, Tema::secundario, 3);
        campo(1, r.minuto, 150, 26, 3);
        campo(2, r.dia, 60, 66, 2);
        escrever("/", 84, 66, 12, Tema::secundario, 2);
        campo(3, r.mes, 108, 66, 2);
        escrever("/", 132, 66, 12, Tema::secundario, 2);
        campo(4, r.ano, 168, 66, 2);
        escrever(erro ? "Erro ao ajustar relógio" : "Esq/Dir: campo   Cima/Baixo: ajustar",
                 120, 100, 224, erro ? Tema::perigo : Tema::secundario);
        dica("Enter: salvar   Esc: cancelar");
    }

    void desenharSobre() {
        auto& tela = M5Cardputer.Display;
        cabecalho("Sobre");
        tela.setTextSize(1);
        auto linha = [&](int y, const char* nome, const char* valor) {
            tela.setTextColor(Tema::secundario);
            tela.drawString(nome, 8, y);
            tela.setTextColor(Tema::texto);
            tela.drawString(valor, 232 - tela.textWidth(valor), y);
        };
        char valor[40];
        snprintf(valor, sizeof(valor), "Chorinho %s", Firmware::versao);
        linha(26, "Firmware", valor);
        snprintf(valor, sizeof(valor), "%s  %u MHz", ESP.getChipModel(), unsigned(ESP.getCpuFreqMHz()));
        linha(45, "CPU", valor);
        snprintf(valor, sizeof(valor), "%u / %u KiB", unsigned(ESP.getFreeHeap() / 1024),
                 unsigned(ESP.getHeapSize() / 1024));
        linha(64, "Heap livre/total", valor);
        snprintf(valor, sizeof(valor), "%u KiB", unsigned(ESP.getMinFreeHeap() / 1024));
        linha(83, "Heap mín. livre", valor);
        snprintf(valor, sizeof(valor), "%u MiB", unsigned(ESP.getFlashChipSize() / 1048576));
        linha(102, "Flash total", valor);
        dica("Enter / Esc: voltar");
    }

    void desenharAjuste(const Ajuste* edicao, bool erroAoSalvar, bool erroPrevia) {
        auto& tela = M5Cardputer.Display;
        const bool audio = edicao == &Ajustes::volume;
        cabecalho(audio ? "Áudio" : "Tela");
        char valor[24];
        snprintf(valor, sizeof(valor), "%s  %d%%", audio ? "Volume" : "Brilho", edicao->percentual());
        const int centro = tela.width() / 2;
        constexpr int inicioConteudo = 21;
        const int meio = (inicioConteudo + inicioRodape()) / 2;
        constexpr int largura = 200;
        escrever(valor, centro, meio - 34, 210, Tema::texto, 1.5f);
        tela.drawRoundRect(centro - largura / 2 - 3, meio - 8, largura + 6, 16, 3, Tema::secundario);
        const int preenchido = edicao->percentual() * largura / 100;
        if (preenchido) tela.fillRect(centro - largura / 2, meio - 5, preenchido, 10, Tema::destaque);
        escrever(erroAoSalvar ? "Falha ao salvar. Tente novamente" :
                 erroPrevia ? "Prévia indisponível" : "<   Ajustar   >",
                 centro, meio + 22, 226, (erroAoSalvar || erroPrevia) ? Tema::titulo : Tema::secundario);
        dica("Enter: salvar   Esc: cancelar");
    }

}
