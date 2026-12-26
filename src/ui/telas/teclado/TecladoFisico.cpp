#include "ui/Desempenho.h"
#include "TecladoFisico.h"
#include "services/conectividade/TecladoUsb.h"
#include "services/conectividade/TecladoBle.h"
#include "ui/componentes/IndicadorEspera.h"
#include "ui/componentes/Texto.h"
#include "ui/componentes/DesenhoIcone.h"

namespace TecladoFisico {
    using namespace TecladoHid;
    using EstadoBle = TecladoBle::Estado;
    static Sessao sessao;
    static EstadoBle estadoBle;
    static CodigoPareamento codigo;
    static bool aguardarSoltar;
    static bool iniciandoBle;
    static bool suspenso;
    static bool bloquearEntrada;
    static IndicadorEspera indicador;

    static bool bluetooth() { return sessao.modo == Modo::Bluetooth; }
    bool aberto() { return sessao.estado != Estado::Fechado; }

    static bool enviar(const Relatorio& teclas) {
        return bluetooth() ? TecladoBle::atualizarTeclas(teclas) : TecladoUsb::atualizarTeclas(teclas);
    }

    void abrir(Modo modo) {
        if (aberto()) return;
        codigo = {};
        estadoBle = EstadoBle::Anunciando;
        iniciandoBle = modo == Modo::Bluetooth;
        sessao.abrir(modo, true);
    }

    void fechar() {
        if (!aberto()) return;
        indicador.finalizar();
        if (sessao.estado == Estado::Ativo && !enviar({}) && !bluetooth()) {
            delay(5);
            enviar({});
        }
        if (bluetooth()) TecladoBle::fechar();
        iniciandoBle = false;
        suspenso = false;
        bloquearEntrada = false;
        codigo = {};
        sessao = {};
    }

    void suspender() {
        if (!aberto() || suspenso) return;
        if (!bluetooth() || iniciandoBle || !TecladoBle::suspender() || !sessao.suspender(enviar)) {
            fechar();
            return;
        }
        indicador.finalizar();
        codigo = {};
        aguardarSoltar = true;
        suspenso = true;
    }

    void retomar() {
        if (!suspenso) return;
        suspenso = false;
        if (!TecladoBle::retomar()) fechar();
    }

    static bool digitarCodigo(int pressionadas, const Keyboard_Class::KeysState& teclas) {
        if (!pressionadas) {
            aguardarSoltar = false;
            return false;
        }
        if (aguardarSoltar) return false;
        aguardarSoltar = true;
        if (pressionadas != 1) return false;
        if (teclas.del) return codigo.apagar();
        if (teclas.enter) {
            if (!codigo.completo()) return false;
            TecladoBle::enviarCodigo(codigo.valor());
            codigo = {};
            return true;
        }
        if (teclas.hid_keys.size() != 1) return false;
        const uint8_t tecla = teclas.hid_keys.front();
        if (tecla < 0x1e || tecla > 0x27) return false;
        return codigo.digitar(tecla == 0x27 ? '0' : '1' + tecla - 0x1e);
    }

    bool atualizar(bool visivel) {
        if (!aberto() || suspenso) return false;
        auto& fisico = M5Cardputer.Keyboard;
        const auto& teclas = fisico.keysState();
        if (!fisico.isPressed()) bloquearEntrada = false;
        if (!visivel && fisico.isPressed()) bloquearEntrada = true;
        if (visivel && !bloquearEntrada && teclas.fn && teclas.del) {
            fechar();
            return true;
        }
        if (visivel) indicador.atualizar();
        if (iniciandoBle) {
            iniciandoBle = false;
            sessao.abrir(Modo::Bluetooth, TecladoBle::abrir());
            return true;
        }
        const auto novoEstado = bluetooth() ? TecladoBle::estado() : EstadoBle::Anunciando;
        const bool mudouBle = estadoBle != novoEstado;
        if (mudouBle) {
            estadoBle = novoEstado;
            codigo = {};
            aguardarSoltar = true;
        }
        const bool conectado = bluetooth() ? estadoBle == EstadoBle::Pronto : TecladoUsb::conectado();
        const bool mudouSessao = sessao.conectar(conectado);
        const bool mudou = mudouBle || mudouSessao;
        if (!visivel || bloquearEntrada) {
            aguardarSoltar = true;
            if (sessao.estado == Estado::Ativo && sessao.anterior != Relatorio{} && enviar({}))
                sessao.anterior = {};
            return mudou;
        }
        if (estadoBle == EstadoBle::DigitarCodigo) {
            const bool editou = digitarCodigo(fisico.isPressed(), teclas);
            return mudou || editou;
        }
        if (estadoBle == EstadoBle::CompararCodigo) {
            const auto pressionadas = fisico.isPressed();
            if (!pressionadas) aguardarSoltar = false;
            else if (!aguardarSoltar) {
                aguardarSoltar = true;
                if (pressionadas == 1 && (teclas.enter || teclas.del)) {
                    TecladoBle::confirmarCodigo(teclas.enter);
                    return true;
                }
            }
            return mudou;
        }
        if (sessao.ativar(fisico.isPressed(), enviar)) return true;
        if (sessao.estado != Estado::Ativo) return mudou;

        const auto atual = sessao.ler(teclas.modifiers, teclas.fn, teclas.hid_keys.data(), teclas.hid_keys.size());
        if (atual != sessao.anterior && enviar(atual)) sessao.anterior = atual;
        return mudou;
    }

    void desenhar() {
        const bool ble = bluetooth();
        UI_TELA(ble ? "teclado_ble" : "teclado_usb");
        const bool falha = sessao.estado == Estado::Falha;
        const bool aguardando = sessao.estado == Estado::AguardandoSoltar;
        const bool conectado = aguardando || sessao.estado == Estado::Ativo;
        const bool esperandoBle = ble && !falha && !conectado &&
                                  (estadoBle == EstadoBle::Anunciando || estadoBle == EstadoBle::Pareando ||
                                   estadoBle == EstadoBle::Preparando);
        using namespace Menu;
        const bool mostrarUsb = !ble && conectado;
        cabecalho(ble ? "Teclado Bluetooth" : "Teclado USB",
                  Layout::margem + (mostrarUsb ? 18 : 0));
        if (mostrarUsb) {
            const auto cor = sessao.estado == TecladoHid::Estado::Ativo ? Tema::titulo : Tema::destaque;
            desenharIcone(Icones::Usb, Layout::margem, 2, cor);
        }
        const char* titulo = "Aguardando USB";
        const char* instrucao = "Conecte um cabo de dados";
        const char* rodape = "Fn + Backspace: voltar";
        if (iniciandoBle) {
            titulo = "Iniciando Bluetooth";
            instrucao = "Preparando o teclado";
        } else if (conectado) {
            titulo = aguardando ? "Solte as teclas" : "Teclado ativo";
            instrucao = "Fn + setas para navegar";
        } else if (falha) {
            titulo = "Bluetooth indisponível";
            instrucao = "Saia e tente novamente";
        } else if (ble) {
            switch (estadoBle) {
                case EstadoBle::Anunciando:
                    titulo = "Chorinho";
                    instrucao = "Procure Chorinho no Bluetooth";
                    break;
                case EstadoBle::Pareando:
                    titulo = "Pareando";
                    instrucao = "Acompanhe no outro dispositivo";
                    break;
                case EstadoBle::DigitarCodigo: {
                    char entrada[CodigoPareamento::tamanho + 1] = {};
                    for (unsigned i = 0; i < CodigoPareamento::tamanho; ++i)
                        entrada[i] = i < codigo.quantidade() ? '*' : '_';
                    centralizar(entrada, 60, Tema::secundario);
                    titulo = "Digite o código aqui";
                    instrucao = "Use o código da outra tela e Enter";
                    break;
                }
                case EstadoBle::MostrarCodigo:
                case EstadoBle::CompararCodigo: {
                    const bool comparar = estadoBle == EstadoBle::CompararCodigo;
                    char pin[7];
                    snprintf(pin, sizeof pin, "%06lu", (unsigned long)TecladoBle::codigoVisivel());
                    centralizar(pin, 60, Tema::titulo);
                    titulo = comparar ? "Compare os códigos" : "Código de pareamento";
                    instrucao = comparar ? "Confirme nas duas telas se forem iguais" : "Digite o código no outro dispositivo";
                    if (comparar) rodape = "Enter: confirmar   Backspace: recusar";
                    break;
                }
                case EstadoBle::Preparando:
                    titulo = "Pareado";
                    instrucao = "Aguardando o dispositivo ativar o teclado";
                    break;
                case EstadoBle::FalhaPareamento:
                    titulo = "Pareamento interrompido";
                    instrucao = "Selecione Chorinho novamente";
                    break;
                case EstadoBle::Pronto: break;
            }
        }
        if (esperandoBle) indicador.desenhar();
        else indicador.finalizar();
        centralizar(titulo, esperandoBle ? 25 : 38,
                    conectado && !aguardando ? Tema::ativo : Tema::titulo, Layout::Fonte::destaque);
        centralizar(instrucao, esperandoBle ? 100 : 74, Tema::secundario);
        dica(rodape);
    }
}
