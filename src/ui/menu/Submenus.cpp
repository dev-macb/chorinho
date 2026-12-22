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
        if (estado.emUsb() || estado.emBluetooth()) {
            const bool ble = estado.emBluetooth();
            constexpr Icones::Simbolo usb[] = {Icones::Voltar, Icones::Teclado, Icones::BadUsb};
            cabecalho(ble ? "Bluetooth" : "USB");
            for (size_t i = 0; i < estado.total(); ++i)
                linhaLista(i, estado.linha() == i, usb[i], ble ? itensBluetooth[i] : itensUsb[i]);
            dica(estado.tecladoBluetoothSelecionado() ? "Enter: usar teclado Bluetooth" :
                 estado.tecladoUsbSelecionado() ? "Enter: usar teclado USB" :
                 estado.badUsbSelecionado() ? "Enter: simulação local" : "Enter / Esc: voltar");
            return;
        }
        constexpr const char* redes[] = {"Voltar", "Wi-Fi", "Bluetooth"};
        constexpr Icones::Simbolo iconesRede[] = {Icones::Voltar, Icones::Wifi, Icones::Bluetooth};
        constexpr const char* opcoes[][Sistema::itensArmazenamento] = {
            {"Voltar", "Reiniciar", "Consultar Bateria"},
            {"Voltar", "Ler do SD", "Salvar no SD", "Restaurar padrões", "Formatar cartão SD"}
        };
        constexpr Icones::Simbolo simbolos[][Sistema::itensArmazenamento] = {
            {Icones::Voltar, Icones::Energia, Icones::Diagnostico},
            {Icones::Voltar, Icones::Carregar, Icones::Salvar, Icones::Sistema, Icones::Cartao}
        };
        const bool armazenamento = sistema.emArmazenamento();
        cabecalho(emConectividade ? "Conectividade" : armazenamento ? "Armazenamento" : emSistema ? "Energia" : nomes[estado.categoria()]);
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
        else if (emSistema) dica("Enter: selecionar   Esc: voltar");
        else if (estado.bluetoothSelecionado()) dica("Enter: abrir Bluetooth");
        else if (estado.usbSelecionado()) dica("Enter: abrir USB");
        else if (estado.relogioSelecionado()) dica("Enter: abrir relógio");
        else if (estado.reprodutorSelecionado()) dica("Enter: escolher áudio no SD");
        else if (estado.gravadorSelecionado()) dica("Enter: abrir microfone");
        else if (estado.diagnosticoSelecionado()) dica("Enter: testar componentes");
        else if (estado.conectividadeSelecionada()) dica("Enter: configurar rádios");
        else if (estado.dataHoraSelecionada()) dica("Enter: ajustar data e hora");
        else if (estado.armazenamentoSelecionado()) dica("Enter: abrir armazenamento");
        else if (estado.internoSelecionado()) dica("Enter: consultar espaço");
        else if (estado.cartaoSelecionado()) dica("Enter: consultar cartão");
        else if (estado.telaSelecionada()) dica("Enter: ajustar tela e áudio");
        else if (estado.energiaSelecionada()) dica("Enter: abrir energia");
        else if (estado.sobreSelecionado()) dica("Enter: informações");
        else dica("Em desenvolvimento");
    }

    void desenharBateria() {
        cabecalho("Consultar Bateria");
        const auto bateria = Energia::lerBateria();
        M5Cardputer.Display.fillRect(0, 22, 240, 94, Tema::fundo);
        if (bateria.valida()) {
            char info[32];
            snprintf(info, sizeof info, "%d%%    %d mV", bateria.nivel, bateria.mv);
            escrever(info, 120, 42, 224, Tema::texto, 2.0f);
        } else escrever("Bateria indisponível", 120, 45, 224, Tema::texto, 1.25f);
        const bool carga = Energia::indicadorVerde();
        escrever(carga ? Energia::estadoCarga() : "Sem indicação de carga",
                 120, 82, 224, carga ? Tema::ativo : Tema::secundario);
        dica("Enter / Esc: voltar");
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

    void desenharTela(PainelTela::Item linha, bool bloqueio, bool erro, bool erroPrevia) {
        cabecalho("Tela e Notificação");
        char brilho[8], volume[8];
        snprintf(brilho, sizeof brilho, "%d%%", Ajustes::brilho.percentual());
        snprintf(volume, sizeof volume, "%d%%", Ajustes::volume.percentual());
        constexpr Icones::Simbolo icones[] = {
            Icones::Voltar, Icones::Tela, Icones::Audio, Icones::Timer, Icones::Cadeado
        };
        const char* valores[] = {nullptr, brilho, volume, Energia::tempo.valor().nome, bloqueio ? "Sim" : "Não"};
        const unsigned inicio = inicioLista(linha);
        for (unsigned i = inicio; i < PainelTela::Total && i < inicio + linhasVisiveis; ++i) {
            const float escala = i == PainelTela::Bloqueio ? 0.86f : i == PainelTela::Inatividade ? 1.25f : 1.5f;
            linhaLista(i - inicio, i == linha, icones[i], PainelTela::nomes[i], valores[i], false, escala);
        }
        rolagemLista(inicio, PainelTela::Total);
        dica(erro ? "Falha ao salvar. Enter: tentar de novo" :
             erroPrevia ? "Prévia indisponível   Esc: cancelar" :
             linha ? "< > ajustar  Enter: OK  Esc: cancelar" : "Enter / Esc: cancelar");
    }

}
