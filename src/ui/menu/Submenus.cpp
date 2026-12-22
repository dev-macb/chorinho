#include "Submenus.h"
#include "Texto.h"
#include "Icones.h"
#include "services/Ajustes.h"
#include "services/Energia.h"
#include <cstdio>

namespace Menu {
    void desenharSubmenu(const Estado& estado, const Sistema& sistema, bool emConectividade, size_t linhaRadio) {
        const bool emSistema = sistema.fase() != Sistema::Fase::Fechado;
        constexpr const char* redes[] = {"Voltar", "Wi-Fi", "Bluetooth"};
        constexpr Icones::Simbolo iconesRede[] = {Icones::Voltar, Icones::Wifi, Icones::Bluetooth};
        constexpr const char* opcoes[] = {"Voltar", "Reiniciar", "Restaurar padrões"};
        constexpr Icones::Simbolo simbolos[] = {Icones::Voltar, Icones::Energia, Icones::Sistema};
        auto& tela = M5Cardputer.Display;
        cabecalho(emConectividade ? "Conectividade" : emSistema ? "Sistema" : nomes[estado.categoria()]);
        if (sistema.fase() == Sistema::Fase::Erro) {
            escrever("Falha ao restaurar", 120, 45, 224, Tema::titulo, 1.5f);
            dica("Enter / Esc: voltar");
            return;
        }
        if (sistema.fase() == Sistema::Fase::Confirmacao) {
            const bool restaurar = sistema.linha() == 2;
            escrever(restaurar ? "Restaurar padrões?" : "Reiniciar agora?",
                     120, 28, 224, Tema::texto, 1.5f);
            escrever(restaurar ? "Apaga os ajustes e reinicia." : "Mantém os ajustes salvos.",
                     120, 52, 224, Tema::texto);
            const bool sim = sistema.confirma();
            tela.drawRoundRect(sim ? 124 : 8, 75, 108, 27, 4, sim && restaurar ? Tema::perigo : Tema::destaque);
            escrever("Cancelar", 62, 81, 100, sim ? Tema::secundario : Tema::destaque, 1.25f);
            escrever(restaurar ? "Restaurar" : "Reiniciar", 178, 81, 100,
                     restaurar ? Tema::perigo : sim ? Tema::titulo : Tema::secundario, 1.25f);
            dica("< > escolher  Enter: OK  Esc: voltar");
            return;
        }
        constexpr size_t visiveis = 4;
        const size_t atual = emConectividade ? linhaRadio : emSistema ? sistema.linha() : estado.linha();
        const size_t total = (emConectividade || emSistema) ? 3 : estado.total();
        const size_t inicio = atual < visiveis ? 0 : atual - visiveis + 1;
        tela.setTextSize(1.5f);
        for (size_t i = inicio; i < total && i < inicio + visiveis; ++i) {
            const int y = 23 + 24 * (i - inicio);
            if (i == atual) tela.drawRoundRect(8, y, 218, 22, 3, Tema::destaque);
            const auto corIcone = i == atual ? Tema::titulo : Tema::secundario;
            const auto simbolo = emConectividade ? iconesRede[i] : emSistema ? simbolos[i] : Icones::submenus[estado.categoria()][i];
            const auto& icone = Icones::simbolos[simbolo];
            for (int linha = 0; linha < 8; ++linha) {
                for (int x = 0; x < 8; ++x) {
                    if (icone[linha] & (0x80 >> x)) {
                        tela.fillRect(15 + 2 * x, y + 3 + 2 * linha, 2, 2, corIcone);
                    }
                }
            }
            const bool radio = emConectividade && i > 0;
            const bool ligado = radio && Conectividade::ativo(radios[i - 1]);
            const auto corTexto = i == atual ? Tema::destaque : Tema::secundario;
            tela.setTextColor(corTexto);
            const auto nome = emConectividade ? redes[i] : emSistema ? opcoes[i] : itens[estado.categoria()][i];
            tela.drawString(nome, 39, y + 2);
            if (radio) {
                tela.setTextSize(1);
                tela.setTextColor(ligado ? Tema::ativo : corTexto);
                const char* status = ligado ? "Ligado" : "Desligado";
                tela.drawString(status, 218 - tela.textWidth(status), y + 5);
                tela.setTextSize(1.5f);
            }
        }
        if (total > visiveis) {
            tela.drawFastVLine(231, 23, 94, Tema::secundario);
            tela.fillRect(230, 23 + inicio * 94 / total, 3, visiveis * 94 / total, Tema::destaque);
        }
        if (!atual) dica("Enter / Esc: voltar");
        else if (emConectividade) dica(Conectividade::aviso(radios[atual - 1]));
        else if (emSistema) dica("Enter: selecionar   Esc: voltar");
        else if (estado.conectividadeSelecionada()) dica("Enter: configurar rádios");
        else if (estado.sistemaSelecionado()) dica("Enter: abrir sistema");
        else if (estado.telaSelecionada()) dica("Enter: ajustar brilho");
        else if (estado.audioSelecionado()) dica("Enter: ajustar volume");
        else if (estado.energiaSelecionada()) dica("Enter: bateria e tela");
        else if (estado.sobreSelecionado()) dica("Enter: informações");
        else dica("Em desenvolvimento");
    }

    void desenharBateria() {
        auto& tela = M5Cardputer.Display;
        const auto bateria = Energia::lerBateria();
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
        snprintf(valor, sizeof(valor), "Chorinho %s", Tema::versao);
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
