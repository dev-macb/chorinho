#include "Infravermelho.h"
#include "services/armazenamento/TarefaSD.h"
#include "services/conectividade/Infravermelho.h"
#include "services/conectividade/PerfisIR.h"
#include "services/sistema/Entrada.h"
#include "ui/componentes/Confirmacao.h"
#include "ui/componentes/Grade.h"
#include "ui/componentes/Lista.h"
#include <core/interface/Grade.h>
#include <core/conectividade/TvBGone.h>

namespace Menu {
namespace ControleIR {
    using namespace Infravermelho;
    namespace CatalogoTv = Infravermelho::TvBGone;
    using EstadoIR = Infravermelho::Estado;
    namespace {
        enum class Tela { Fechada, Lista, Tipos, Futuro, SequenciaTv, Codigo, Lendo, Cancelando, Perfis, Grade, Comandos, Erro };
        enum Destino { EnviarCodigo, Controles, TvBGone, ModulosExternos };
        constexpr BotaoGrade destinos[] = {
            {"Enviar código", Icones::CodigoIR}, {"Controles", Icones::Controle},
            {"TV-B-Gone", Icones::Televisor}, {"Módulos externos", Icones::Perifericos}
        };
        constexpr unsigned quantidade = sizeof destinos / sizeof *destinos;
        // Na ordem de Infravermelho::Aparelho.
        constexpr BotaoGrade aparelhos[] = {
            {"TV", Icones::Televisor}, {"Som", Icones::AltoFalante}, {"Ar-condicionado", Icones::ArCondicionado}
        };
        constexpr unsigned totalAparelhos = sizeof aparelhos / sizeof *aparelhos;
        // Na ordem de Infravermelho::Funcao. O som usa só os quatro primeiros.
        constexpr BotaoGrade controles[] = {
            {"Ligar", Icones::LigarIR}, {"Mudo", Icones::MudoIR}, {"Vol+", Icones::VolumeMais},
            {"Vol−", Icones::VolumeMenos}, {"Canal ◀", Icones::CanalAnterior}, {"Canal ▶", Icones::CanalSeguinte}
        };

        Tela tela = Tela::Fechada;
        unsigned destino = EnviarCodigo, tipo = 0, linhaPerfil = 0, focoComando = 0;
        Cartao::TarefaSD tarefa;
        PerfisIR::Resultado resultado;
        CatalogoPerfis catalogo;
        Perfil perfil;
        // A última escolha de cada aparelho recebe o foco até reiniciar.
        std::string ultimos[totalAparelhos];
        bool abrindoPerfil = false;
        uint64_t teclasAnteriores = 0;
        Formulario formulario;

        CatalogoTv::Sequencia sequenciaTv;
        using FaseTv = CatalogoTv::Sequencia::Fase;
        CatalogoTv::Regiao regiaoTv = CatalogoTv::Regiao::Americas;
        EscolhaConfirmacao escolhaTv;
        bool confirmandoTv = false;

        bool enviarTv(unsigned posicao) { return transmitir(CatalogoTv::onda(regiaoTv, posicao)); }

        void desenharTv() {
            cabecalho("TV-B-Gone");
            if (confirmandoTv) {
                confirmar("Iniciar sequência?", "Aponte para sua TV", "Iniciar", escolhaTv.selecionado);
                return;
            }
            if (sequenciaTv.fase == FaseTv::Inativa) {
                linhaLista(0, regiaoTv == CatalogoTv::Regiao::Americas, Icones::Televisor, "Américas");
                linhaLista(1, regiaoTv == CatalogoTv::Regiao::Europa, Icones::Televisor, "Europa");
                if (!emissor().disponivel) centralizar("Emissor indisponível", 91, Tema::texto);
                dica("Setas: região   Enter: selecionar");
                return;
            }
            const char* mensagem = "Enviando códigos";
            if (sequenciaTv.fase == FaseTv::Concluida) mensagem = "Sequência concluída";
            else if (sequenciaTv.fase == FaseTv::Cancelada) mensagem = "Sequência cancelada";
            else if (sequenciaTv.fase == FaseTv::Falha) mensagem = "Falha no envio";
            centralizar(mensagem, 44, Tema::texto, Layout::Fonte::destaque);
            char progresso[36];
            snprintf(progresso, sizeof progresso, "%u de %u códigos", sequenciaTv.enviados,
                     CatalogoTv::total(regiaoTv));
            centralizar(progresso, 72, Tema::texto);
            dica(sequenciaTv.ativa() ? "Esc: cancelar" : "Enter: regiões   Esc: voltar");
        }

        bool tratarTv(Acao acao) {
            if (confirmandoTv) {
                using Resultado = EscolhaConfirmacao::Resultado;
                if (acao == Acao::Nenhuma || acao == Acao::Cima || acao == Acao::Baixo) return false;
                const auto resultado = escolhaTv.aplicar(acao);
                confirmandoTv = resultado == Resultado::Aguardar;
                if (resultado == Resultado::Confirmar)
                    sequenciaTv.iniciar(CatalogoTv::total(regiaoTv), enviarTv);
                return true;
            }
            if (sequenciaTv.ativa()) {
                if (acao != Acao::Voltar) return false;
                sequenciaTv.cancelar();
                cancelar();
                return true;
            }
            if (acao == Acao::Voltar) {
                tela = Tela::Lista;
                return true;
            }
            if (sequenciaTv.fase != FaseTv::Inativa) {
                if (acao != Acao::Confirmar) return false;
                sequenciaTv = {};
                return true;
            }
            if (acao == Acao::Confirmar && emissor().pronto()) {
                escolhaTv = {};
                confirmandoTv = true;
                return true;
            }
            if (acao != Acao::Cima && acao != Acao::Baixo &&
                acao != Acao::Esquerda && acao != Acao::Direita) return false;
            regiaoTv = regiaoTv == CatalogoTv::Regiao::Americas ? CatalogoTv::Regiao::Europa :
                                                               CatalogoTv::Regiao::Americas;
            return true;
        }

        Aparelho aparelho() { return Aparelho(tipo); }

        bool listarPerfis() {
            resultado = PerfisIR::listar(aparelho(), catalogo);
            return resultado == PerfisIR::Resultado::Pronto;
        }

        bool abrirPerfil() {
            resultado = PerfisIR::abrir(aparelho(), catalogo.nomes[linhaPerfil - 1], perfil);
            return resultado == PerfisIR::Resultado::Pronto;
        }

        void iniciarLeitura(bool abrir) {
            abrindoPerfil = abrir;
            tela = Tela::Lendo;
            if (tarefa.iniciar(Cartao::Operacao::Ler, abrir ? abrirPerfil : listarPerfis, millis())) return;
            resultado = PerfisIR::Resultado::Falha;
            tela = Tela::Erro;
        }

        void voltarDaLeitura() { tela = abrindoPerfil ? Tela::Perfis : Tela::Tipos; }

        // Enquanto a tarefa roda, catálogo e perfil pertencem a ela.
        bool verificarLeitura() {
            if (!tarefa.ocupada()) return false;
            switch (tarefa.consultar(millis(), 0)) {
                case Cartao::Situacao::Aguardar:
                case Cartao::Situacao::Exibir: return false;
                case Cartao::Situacao::Cancelada: voltarDaLeitura(); return true;
                case Cartao::Situacao::Falha: tela = Tela::Erro; return true;
                case Cartao::Situacao::Sucesso: break;
            }
            auto& ultimo = ultimos[unsigned(aparelho())];
            if (abrindoPerfil) {
                ultimo = catalogo.nomes[linhaPerfil - 1];
                focoComando = 0;
                tela = aparelho() == Aparelho::Ar ? Tela::Comandos : Tela::Grade;
            } else {
                linhaPerfil = catalogo.nomes.empty() ? 0 : catalogo.posicao(ultimo) + 1;
                tela = Tela::Perfis;
            }
            return true;
        }

        const char* status(EstadoIR estado) {
            switch (estado) {
                case EstadoIR::Enviando: return "Enviando…";
                case EstadoIR::Enviado: return "Enviado";
                case EstadoIR::Falha: return "Falha";
                case EstadoIR::Cancelado: return "Cancelado";
                default: return "";
            }
        }

        const char* motivoEmissor() {
            switch (emissor().falha) {
                case Falha::Inicializacao: return "Falha ao iniciar o emissor";
                case Falha::Hardware: return "Falha no periférico IR";
                case Falha::Prazo: return "Tempo de transmissão esgotado";
                default: return "";
            }
        }

        void cabecalhoIR() {
            constexpr int esquerdaStatus = 128;
            const auto& ir = emissor();
            const char* mensagem = ir.disponivel ? status(ir.estado) : "Indisponível";
            const char* titulo = tela == Tela::Lista ? "Infravermelho" :
                tela == Tela::Tipos || tela == Tela::Codigo ? destinos[destino].rotulo : aparelhos[tipo].rotulo;
            if (formulario.confirmando) titulo = "Confirmar envio";
            if (tela == Tela::Grade || tela == Tela::Comandos) titulo = ultimos[tipo].c_str();
            limparCabecalho();
            fonte(Layout::Fonte::titulo);
            M5Cardputer.Display.setTextColor(Tema::titulo);
            nomeLimitado(titulo, Layout::margem, 2, *mensagem ? esquerdaStatus - 2 * Layout::margem : Layout::util);
            if (*mensagem)
                escrever(mensagem, 181, 4, 106, ir.falha == Falha::Nenhuma ? Tema::texto : Tema::perigo);
        }

        void lista(Linhas linhas = {}) {
            for (unsigned i = 0; i < quantidade; ++i) {
                if (linhas.inclui(i)) linhaLista(i, i == destino, destinos[i].icone, destinos[i].rotulo);
            }
            if (linhas.completa()) rolagemLista(0, quantidade);
            dica("↑↓ escolher   Enter: abrir   Esc: voltar");
        }

        void tipos(Linhas linhas = {}) {
            for (unsigned i = 0; i < totalAparelhos; ++i)
                if (linhas.inclui(i)) linhaLista(i, i == tipo, aparelhos[i].icone, aparelhos[i].rotulo);
            dica("↑↓ escolher   Enter: abrir   Esc: voltar");
        }

        void perfis(Linhas linhas = {}) {
            if (catalogo.nomes.empty()) {
                char origem[64];
                snprintf(origem, sizeof origem, "Copie arquivos .ir para %s", PerfisIR::pasta(aparelho()));
                centralizar("Nenhum perfil no cartão", 45, Tema::texto, Layout::Fonte::destaque);
                centralizar(origem, 72, Tema::secundario);
                dica("Enter: ler de novo   Esc: voltar");
                return;
            }
            const unsigned total = catalogo.nomes.size() + 1;
            const unsigned inicio = inicioLista(linhaPerfil);
            for (unsigned i = inicio; i < total && i < inicio + linhasVisiveis; ++i) {
                if (!linhas.inclui(i - inicio)) continue;
                if (!i) linhaLista(0, i == linhaPerfil, Icones::Carregar, "Atualizar lista");
                else linhaLista(i - inicio, i == linhaPerfil, aparelhos[tipo].icone, catalogo.nomes[i - 1].c_str());
            }
            if (linhas.completa()) rolagemLista(inicio, total);
            dica(!linhaPerfil ? "Enter: atualizar   Esc: voltar" : catalogo.cortado ? "Limite: 64 perfis   Enter: abrir"
                                  : "Enter: abrir perfil   Esc: voltar");
        }

        Icones::Simbolo iconeComando(const std::string& nome) {
            struct Regra { const char* trecho; Icones::Simbolo icone; };
            static constexpr Regra regras[] = {
                {"swing", Icones::Swing}, {"fan", Icones::Ventilador}, {"vent", Icones::Ventilador},
                {"mod", Icones::ModoIR}, {"ligar", Icones::LigarIR}, {"power", Icones::LigarIR}
            };
            const auto texto = normalizar(nome);
            for (const auto& regra : regras)
                if (texto.find(regra.trecho) != std::string::npos) return regra.icone;
            return texto == "on" || texto == "off" ? Icones::LigarIR : Icones::CodigoIR;
        }

        void dicaComando() {
            const auto& comando = perfil.comandos[focoComando];
            if (emissor().estado == EstadoIR::Enviando) dica("Esc: cancelar transmissão");
            else if (!emissor().disponivel) dica("Emissor indisponível   Esc: voltar");
            else if (comando.nome.empty()) dica("Este perfil não tem o comando   Esc: voltar");
            else if (!comando.onda.pronto()) dica("Sinal sem suporte   Esc: voltar");
            else if (perfil.cortado) dica("Perfil grande, lido em parte   Enter: enviar");
            else dica("Enter: enviar   Esc: perfis");
        }

        void comandos(Linhas linhas = {}) {
            const unsigned total = perfil.comandos.size();
            const unsigned inicio = inicioLista(focoComando);
            for (unsigned i = inicio; i < total && i < inicio + linhasVisiveis; ++i) {
                if (!linhas.inclui(i - inicio)) continue;
                const auto& comando = perfil.comandos[i];
                linhaLista(i - inicio, i == focoComando, iconeComando(comando.nome), comando.nome.c_str(),
                           comando.onda.pronto() ? nullptr : "Sem suporte");
            }
            if (linhas.completa()) rolagemLista(inicio, total);
            dicaComando();
        }

        void celula(unsigned item) {
            botaoGrade(item, perfil.comandos.size(), controles[item], item == focoComando,
                       emissor().disponivel && perfil.comandos[item].onda.pronto());
        }

        const char* motivoLeitura() {
            switch (resultado) {
                case PerfisIR::Resultado::SemCartao: return "Cartão indisponível";
                case PerfisIR::Resultado::Invalido: return "Arquivo .ir inválido";
                case PerfisIR::Resultado::SemComandos: return "Nenhum comando aceito";
                default: return "Erro ao ler o cartão";
            }
        }

        void campo(unsigned linha) {
            static constexpr const char* rotulos[] = {"Protocolo", "Endereço", "Comando"};
            static constexpr Icones::Simbolo icones[] = {Icones::Infravermelho, Icones::Editar, Icones::CodigoIR};
            linhaLista(linha, linha == formulario.foco, icones[linha], rotulos[linha]);
            const char* valor = nome(formulario.protocolo);
            auto cor = emissor().disponivel ? Tema::texto : Tema::desabilitado;
            uint16_t numero;
            if (linha == Formulario::Endereco) {
                valor = formulario.endereco.texto();
                if (!formulario.enderecoValido(numero)) cor = Tema::perigo;
            } else if (linha == Formulario::Comando) {
                valor = formulario.comando.texto();
                if (!formulario.comandoValido(numero)) cor = Tema::perigo;
            }
            escrever(*valor ? valor : "—", 174, Layout::Lista::y(linha) + 3, 96, cor, Layout::Fonte::titulo);
        }

        void avisoFormulario() {
            constexpr int y = Layout::Lista::y(3);
            limparFaixa(y, Layout::Lista::altura);
            const char* mensagem = nullptr;
            using Aviso = Formulario::Aviso;
            switch (formulario.aviso) {
                case Aviso::HexInvalido: mensagem = "Corrija o endereço e o comando hex"; break;
                case Aviso::EmissorIndisponivel: mensagem = motivoEmissor(); break;
                case Aviso::Enviando: mensagem = "Transmissão em andamento"; break;
                case Aviso::Limite: mensagem = "Campo cheio. Use Backspace para apagar"; break;
                case Aviso::Nenhum: break;
            }
            if (!mensagem && emissor().falha != Falha::Nenhuma) mensagem = motivoEmissor();
            if (mensagem) {
                centralizar(mensagem, y + 4, Tema::perigo);
            } else {
                const bool estendido = formulario.protocolo == Protocolo::NecEstendido;
                centralizar(estendido ? "Hex · End. até 4 dígitos · Cmd. até 2"
                                      : "Hex · End. e cmd. até 2 dígitos", y + 4, Tema::secundario);
            }
        }

        void dicaFormulario() {
            if (emissor().estado == EstadoIR::Enviando) dica("Esc: cancelar transmissão");
            else if (formulario.foco == Formulario::ProtocoloIR)
                dica("◀▶ protocolo   Enter: revisar   Esc: voltar");
            else dica("Digite em hex   Enter: revisar   Esc: voltar");
        }

        void desenharConfirmacao() {
            const auto codigo = formulario.pendente;
            char detalhe[48];
            snprintf(detalhe, sizeof detalhe, "0x%0*X/0x%02X (%s)?", int(digitosEndereco(codigo.protocolo)),
                     unsigned(codigo.endereco), unsigned(codigo.comando), nome(codigo.protocolo));
            confirmar("Transmitir", detalhe, "Transmitir", formulario.escolha.selecionado);
        }

        bool tratarFormulario(Acao acao, char c) {
            using Efeito = Formulario::Efeito;
            const auto focoAntes = formulario.foco;
            const auto protocoloAntes = formulario.protocolo;
            const auto avisoAntes = formulario.aviso;
            const bool escolhaAntes = formulario.escolha.selecionado;
            const bool editou = c && formulario.editar(c);
            switch (formulario.aplicar(acao, emissor())) {
                case Efeito::Sair: tela = Tela::Lista; return true;
                case Efeito::Transmitir: transmitir(formulario.pendente); return true;
                case Efeito::AbrirConfirmacao:
                case Efeito::FecharConfirmacao: return true;
                case Efeito::CancelarEnvio: cancelar(); return false;
                case Efeito::Nenhum: break;
            }
            if (formulario.confirmando) {
                if (escolhaAntes != formulario.escolha.selecionado) {
                    UI_PARCIAL();
                    confirmar("", "", "Transmitir", formulario.escolha.selecionado, false, true);
                }
                return false;
            }
            const bool mudouProtocolo = protocoloAntes != formulario.protocolo;
            const bool mudouFoco = focoAntes != formulario.foco;
            if (mudouFoco || editou || mudouProtocolo) {
                const unsigned outro = mudouProtocolo ? Formulario::Endereco : focoAntes;
                atualizarLinhas({outro, formulario.foco}, [](Linhas linhas) {
                    for (unsigned i = 0; i < Formulario::Total; ++i) if (linhas.inclui(i)) campo(i);
                    dicaFormulario();
                });
            }
            if (mudouProtocolo || avisoAntes != formulario.aviso) {
                UI_PARCIAL();
                avisoFormulario();
            }
            return false;
        }

        // Retorna true quando a tela precisa ser refeita, como na mudança de página.
        template<class Desenhar>
        bool percorrer(unsigned& foco, unsigned total, Acao acao, Desenhar desenharLinhas) {
            if (total < 2 || (acao != Acao::Cima && acao != Acao::Baixo)) return false;
            const unsigned anterior = foco;
            foco = (foco + (acao == Acao::Cima ? total - 1 : 1)) % total;
            const auto linhas = Linhas::mudanca(anterior, foco);
            if (linhas.completa()) return true;
            atualizarLinhas(linhas, desenharLinhas);
            return false;
        }

        bool tratarComandos(Acao acao) {
            if (acao == Acao::Voltar) {
                if (emissor().estado == EstadoIR::Enviando) { cancelar(); return false; }
                perfil = {};
                tela = Tela::Perfis;
                return true;
            }
            if (acao == Acao::Confirmar) {
                transmitir(perfil.comandos[focoComando].onda);
                return false;
            }
            if (tela == Tela::Comandos) return percorrer(focoComando, perfil.comandos.size(), acao, comandos);
            const unsigned anterior = focoComando;
            focoComando = moverGrade(focoComando, perfil.comandos.size(), acao);
            if (anterior != focoComando) {
                UI_PARCIAL();
                auto& lcd = M5Cardputer.Display;
                lcd.startWrite();
                celula(anterior);
                celula(focoComando);
                limparRodape();
                dicaComando();
                lcd.endWrite();
            }
            return false;
        }

        bool tratarPerfil(Acao acao) {
            const bool voltar = acao == Acao::Voltar, confirmou = acao == Acao::Confirmar;
            switch (tela) {
                case Tela::Lendo:
                    if (!voltar) return false;
                    tarefa.cancelarLeitura();
                    tela = Tela::Cancelando;
                    return true;
                case Tela::Erro:
                    if (voltar) voltarDaLeitura();
                    else if (confirmou) iniciarLeitura(abrindoPerfil);
                    return voltar || confirmou;
                case Tela::Perfis:
                    if (voltar) tela = Tela::Tipos;
                    else if (confirmou) iniciarLeitura(linhaPerfil != 0);
                    else return percorrer(linhaPerfil, catalogo.nomes.size() + 1, acao, perfis);
                    return true;
                case Tela::Grade:
                case Tela::Comandos: return tratarComandos(acao);
                default: return false;
            }
        }

        bool tratar(Acao acao, char c = 0) {
            if (tela == Tela::Codigo) return tratarFormulario(acao, c);
            if (tela == Tela::SequenciaTv) return tratarTv(acao);
            if (tela == Tela::Lista) {
                if (acao == Acao::Voltar) {
                    // Fora da tela, ninguém acompanharia o fim de um envio.
                    cancelar();
                    catalogo = {};
                    perfil = {};
                    tela = Tela::Fechada;
                    return true;
                }
                if (acao == Acao::Confirmar) {
                    if (destino == EnviarCodigo) tela = Tela::Codigo;
                    else if (destino == Controles) tela = Tela::Tipos;
                    else if (destino == TvBGone) {
                        sequenciaTv = {};
                        confirmandoTv = false;
                        tela = Tela::SequenciaTv;
                    } else tela = Tela::Futuro;
                    return true;
                }
                return percorrer(destino, quantidade, acao, lista);
            }
            if (tela == Tela::Tipos) {
                if (acao == Acao::Voltar) tela = Tela::Lista;
                else if (acao == Acao::Confirmar) iniciarLeitura(false);
                else return percorrer(tipo, totalAparelhos, acao, tipos);
                return true;
            }
            if (tela == Tela::Futuro) {
                if (acao == Acao::Voltar || acao == Acao::Confirmar) {
                    tela = Tela::Lista;
                    return true;
                }
                return false;
            }
            return tratarPerfil(acao);
        }

        Acao acaoDaTecla(int base) {
            switch (base) {
                case '`': return Acao::Voltar;
                case Entrada::Enter: return Acao::Confirmar;
                case ';': return Acao::Cima;
                case '.': return Acao::Baixo;
                case ',': return Acao::Esquerda;
                case '/': return Acao::Direita;
                default: return Acao::Nenhuma;
            }
        }

        bool tratarTeclas() {
            const auto atuais = Entrada::mapa();
            const auto novas = atuais & ~teclasAnteriores;
            teclasAnteriores = atuais;
            if (!novas) return false;
            const auto fn = Entrada::estado().fn;
            for (unsigned i = 0, total = Entrada::quantidade(); i < total; ++i) {
                const auto tecla = Entrada::tecla(i);
                if (!(novas & tecla.mascara)) continue;
                const auto base = tecla.base;
                auto acao = acaoDaTecla(base);
                if (base == Entrada::Backspace && (tela != Tela::Codigo || formulario.confirmando ||
                    formulario.foco == Formulario::ProtocoloIR)) acao = Acao::Voltar;
                if (acao != Acao::Nenhuma) return tratar(acao);
                if (base == Entrada::Backspace) return tratar(Acao::Nenhuma, '\b');
                const auto c = tecla.caractere;
                if (!fn && base != Entrada::Tab && c >= 32 && c <= 126)
                    return tratar(Acao::Nenhuma, char(c));
            }
            return false;
        }
    }

    void sincronizarTeclas() { teclasAnteriores = Entrada::mapa(); }

    void abrir() {
        tela = Tela::Lista;
        destino = EnviarCodigo;
        tipo = 0;
        formulario = {};
        sincronizarTeclas();
    }

    bool aberto() { return tela != Tela::Fechada; }
    void suspender(bool bloqueio) {
        if (tela == Tela::SequenciaTv) {
            confirmandoTv = false;
            if (sequenciaTv.cancelar()) cancelar();
        } else if (bloqueio) cancelar();
    }

    void desenhar() {
        UI_TELA("infravermelho");
        if (tela == Tela::SequenciaTv) {
            desenharTv();
            return;
        }
        if (tela == Tela::Futuro) {
            cabecalho(destinos[destino].rotulo);
            centralizar("Em desenvolvimento", 55, Tema::texto);
            dica("Enter / Esc: voltar");
            return;
        }
        cabecalhoIR();
        if (tela == Tela::Lista) lista();
        else if (tela == Tela::Tipos) tipos();
        else if (tela == Tela::Codigo) {
            if (formulario.confirmando) desenharConfirmacao();
            else {
                for (unsigned i = 0; i < Formulario::Total; ++i) campo(i);
                rolagemLista(0, Formulario::Total);
                avisoFormulario();
                dicaFormulario();
            }
        } else if (tela == Tela::Perfis) perfis();
        else if (tela == Tela::Comandos) comandos();
        else if (tela == Tela::Grade) {
            for (unsigned i = 0; i < perfil.comandos.size(); ++i) celula(i);
            dicaComando();
        } else if (tela == Tela::Erro) {
            centralizar(motivoLeitura(), 55, Tema::texto, Layout::Fonte::destaque);
            dica("Enter: tentar de novo   Esc: voltar");
        } else {
            centralizar(tela == Tela::Cancelando ? "Cancelando leitura..." :
                        abrindoPerfil ? "Abrindo perfil..." : "Lendo perfis...", 55, Tema::texto);
            if (tela == Tela::Lendo) dica("Esc: cancelar");
        }
    }

    bool atualizar() {
        const Emissor antes = emissor();
        Infravermelho::atualizar();
        if (verificarLeitura()) return true;
        if (tratarTeclas()) return true;
        if (tela == Tela::SequenciaTv)
            return sequenciaTv.atualizar(millis(), emissor().estado, enviarTv);
        if (antes.estado != emissor().estado || antes.disponivel != emissor().disponivel) {
            if (antes.disponivel != emissor().disponivel && (tela == Tela::Grade || tela == Tela::Comandos)) return true;
            UI_PARCIAL();
            if (tela != Tela::Futuro) cabecalhoIR();
            if (tela == Tela::Grade || tela == Tela::Comandos) {
                limparRodape();
                dicaComando();
            }
            if (tela == Tela::Codigo && !formulario.confirmando) {
                if (formulario.aviso == Formulario::Aviso::Enviando) formulario.aviso = Formulario::Aviso::Nenhum;
                if (antes.disponivel != emissor().disponivel) {
                    atualizarLinhas({}, [](Linhas) {
                        for (unsigned i = 0; i < Formulario::Total; ++i) campo(i);
                        dicaFormulario();
                    });
                } else {
                    limparRodape();
                    dicaFormulario();
                }
                avisoFormulario();
            }
        }
        return false;
    }
}
}
