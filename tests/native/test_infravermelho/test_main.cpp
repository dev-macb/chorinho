#include <core/conectividade/TvBGone.h>
#include <unity.h>
#include <core/interface/Grade.h>
#include <core/conectividade/Infravermelho.h>
#include "test_perfil.h"

using namespace Infravermelho;
using Menu::Acao;
using Efeito = Formulario::Efeito;

void setUp() {}
void tearDown() {}

void foco_da_grade() {
    using Menu::moverGrade;
    TEST_ASSERT_EQUAL_UINT(0, moverGrade(0, 6, Acao::Esquerda));
    TEST_ASSERT_EQUAL_UINT(0, moverGrade(0, 6, Acao::Cima));
    TEST_ASSERT_EQUAL_UINT(1, moverGrade(0, 6, Acao::Direita));
    TEST_ASSERT_EQUAL_UINT(1, moverGrade(1, 6, Acao::Direita));
    TEST_ASSERT_EQUAL_UINT(3, moverGrade(1, 6, Acao::Baixo));
    TEST_ASSERT_EQUAL_UINT(5, moverGrade(3, 6, Acao::Baixo));
    TEST_ASSERT_EQUAL_UINT(5, moverGrade(5, 6, Acao::Baixo));
    TEST_ASSERT_EQUAL_UINT(3, moverGrade(3, 4, Acao::Baixo));
    TEST_ASSERT_EQUAL_UINT(4, moverGrade(2, 5, Acao::Baixo));
    TEST_ASSERT_EQUAL_UINT(4, moverGrade(3, 5, Acao::Baixo));
    TEST_ASSERT_EQUAL_UINT(4, moverGrade(4, 5, Acao::Direita));
    TEST_ASSERT_EQUAL_UINT(2, moverGrade(4, 5, Acao::Cima));
}

void formulario_edita_e_valida_hex() {
    Emissor emissor;
    emissor.configurar(true);
    Formulario form;
    TEST_ASSERT_FALSE(form.editar('a'));
    TEST_ASSERT_TRUE(form.aplicar(Acao::Confirmar, emissor) == Efeito::Nenhum);
    TEST_ASSERT_TRUE(form.aviso == Formulario::Aviso::HexInvalido);
    form.aplicar(Acao::Baixo, emissor);
    TEST_ASSERT_EQUAL_INT(Formulario::Endereco, form.foco);
    form.editar('A');
    form.editar('g');
    uint16_t valor;
    TEST_ASSERT_FALSE(form.enderecoValido(valor));
    form.editar('\b');
    form.editar('1');
    TEST_ASSERT_TRUE(form.enderecoValido(valor));
    TEST_ASSERT_EQUAL_HEX16(0xa1, valor);
    form.editar('0');
    TEST_ASSERT_FALSE(form.enderecoValido(valor));
    form.aplicar(Acao::Cima, emissor);
    form.aplicar(Acao::Direita, emissor);
    TEST_ASSERT_TRUE(form.enderecoValido(valor));
    TEST_ASSERT_EQUAL_HEX16(0xa10, valor);
    form.aplicar(Acao::Esquerda, emissor);
    TEST_ASSERT_FALSE(form.enderecoValido(valor));

    TEST_ASSERT_TRUE(lerHex("0xFFFF", 4, valor));
    TEST_ASSERT_EQUAL_HEX16(0xffff, valor);
    TEST_ASSERT_TRUE(lerHex("0XfF", 2, valor));
    TEST_ASSERT_EQUAL_HEX16(0xff, valor);
    TEST_ASSERT_TRUE(lerHex("0", 2, valor));
    TEST_ASSERT_EQUAL_HEX16(0, valor);
    TEST_ASSERT_FALSE(lerHex("0x", 4, valor));
    TEST_ASSERT_FALSE(lerHex("10b", 2, valor));
    TEST_ASSERT_FALSE(lerHex("10000", 4, valor));
    TEST_ASSERT_FALSE(lerHex(" FF", 4, valor));
    TEST_ASSERT_FALSE(lerHex("-1", 4, valor));
}

void confirmacao_exige_escolha_explicita() {
    Emissor emissor;
    emissor.configurar(true);
    Formulario form;
    form.endereco.iniciar("A1");
    form.comando.iniciar("e");
    TEST_ASSERT_TRUE(form.aplicar(Acao::Confirmar, emissor) == Efeito::AbrirConfirmacao);
    TEST_ASSERT_FALSE(form.escolha.selecionado);
    TEST_ASSERT_TRUE(form.aplicar(Acao::Confirmar, emissor) == Efeito::FecharConfirmacao);
    TEST_ASSERT_TRUE(form.aplicar(Acao::Confirmar, emissor) == Efeito::AbrirConfirmacao);
    form.aplicar(Acao::Direita, emissor);
    TEST_ASSERT_TRUE(form.aplicar(Acao::Voltar, emissor) == Efeito::FecharConfirmacao);
    TEST_ASSERT_EQUAL_STRING("A1", form.endereco.texto());
    TEST_ASSERT_EQUAL_STRING("e", form.comando.texto());
    TEST_ASSERT_TRUE(form.aplicar(Acao::Confirmar, emissor) == Efeito::AbrirConfirmacao);
    TEST_ASSERT_FALSE(form.escolha.selecionado);
    form.aplicar(Acao::Direita, emissor);
    TEST_ASSERT_TRUE(form.aplicar(Acao::Confirmar, emissor) == Efeito::Transmitir);
    TEST_ASSERT_TRUE(form.pendente.protocolo == Protocolo::Nec);
    TEST_ASSERT_EQUAL_HEX16(0xa1, form.pendente.endereco);
    TEST_ASSERT_EQUAL_HEX8(0x0e, form.pendente.comando);
    TEST_ASSERT_TRUE(form.aplicar(Acao::Voltar, emissor) == Efeito::Sair);
}

void emissor_indisponivel_ou_ocupado_bloqueia_envio() {
    Emissor emissor;
    emissor.configurar(false);
    Formulario form;
    form.endereco.iniciar("12");
    form.comando.iniciar("34");
    TEST_ASSERT_FALSE(emissor.disponivel);
    TEST_ASSERT_TRUE(emissor.falha == Falha::Inicializacao);
    TEST_ASSERT_TRUE(form.aplicar(Acao::Confirmar, emissor) == Efeito::Nenhum);
    TEST_ASSERT_TRUE(form.aviso == Formulario::Aviso::EmissorIndisponivel);
    TEST_ASSERT_FALSE(emissor.iniciar(0, true));
    emissor.configurar(true);
    TEST_ASSERT_TRUE(form.aplicar(Acao::Confirmar, emissor) == Efeito::AbrirConfirmacao);
    emissor.falhaAoParar();
    form.aplicar(Acao::Direita, emissor);
    TEST_ASSERT_TRUE(form.aplicar(Acao::Confirmar, emissor) == Efeito::FecharConfirmacao);
    TEST_ASSERT_TRUE(form.aviso == Formulario::Aviso::EmissorIndisponivel);
    emissor.configurar(true);
    TEST_ASSERT_TRUE(emissor.iniciar(1, true));
    TEST_ASSERT_FALSE(emissor.iniciar(2, true));
    TEST_ASSERT_TRUE(form.aplicar(Acao::Confirmar, emissor) == Efeito::Nenhum);
    TEST_ASSERT_TRUE(form.aviso == Formulario::Aviso::Enviando);
    TEST_ASSERT_TRUE(form.aplicar(Acao::Voltar, emissor) == Efeito::CancelarEnvio);
}

void emissor_conclui_cancela_expira_e_permite_tentar_de_novo() {
    Emissor emissor;
    emissor.configurar(true);
    TEST_ASSERT_FALSE(emissor.iniciar(0, false));
    TEST_ASSERT_TRUE(emissor.estado == Estado::Falha);
    TEST_ASSERT_TRUE(emissor.iniciar(1, true));
    TEST_ASSERT_TRUE(emissor.estado == Estado::Enviando);
    TEST_ASSERT_TRUE(emissor.cancelar());
    TEST_ASSERT_TRUE(emissor.estado == Estado::Cancelado);
    TEST_ASSERT_FALSE(emissor.atualizar(2, Sinal::Concluido));
    TEST_ASSERT_TRUE(emissor.estado == Estado::Cancelado);
    TEST_ASSERT_TRUE(emissor.iniciar(UINT32_MAX - 10, true));
    TEST_ASSERT_FALSE(emissor.atualizar(138, Sinal::Aguardando));
    TEST_ASSERT_TRUE(emissor.atualizar(139, Sinal::Aguardando));
    TEST_ASSERT_TRUE(emissor.falha == Falha::Prazo);
    TEST_ASSERT_TRUE(emissor.iniciar(200, true));
    TEST_ASSERT_TRUE(emissor.atualizar(201, Sinal::Erro));
    TEST_ASSERT_TRUE(emissor.falha == Falha::Hardware);
    TEST_ASSERT_TRUE(emissor.iniciar(300, true));
    TEST_ASSERT_FALSE(emissor.atualizar(368, Sinal::Concluido));
    TEST_ASSERT_TRUE(emissor.estado == Estado::Enviado);
    TEST_ASSERT_FALSE(emissor.cancelar());
    // Um sinal longo traz o próprio prazo.
    TEST_ASSERT_TRUE(emissor.iniciar(400, true, 350));
    TEST_ASSERT_FALSE(emissor.atualizar(749, Sinal::Aguardando));
    TEST_ASSERT_TRUE(emissor.atualizar(750, Sinal::Aguardando));
}

void quadros_nec() {
    auto verificar = [](Codigo codigo, uint32_t esperado) {
        const auto quadro = codificarNec(codigo);
        TEST_ASSERT_EQUAL_UINT(9000, quadro.front().marca);
        TEST_ASSERT_EQUAL_UINT(4500, quadro.front().espaco);
        for (unsigned bit = 0; bit < 32; ++bit) {
            TEST_ASSERT_EQUAL_UINT(560, quadro[1 + bit].marca);
            TEST_ASSERT_EQUAL_UINT(esperado & (uint32_t(1) << bit) ? 1690 : 560, quadro[1 + bit].espaco);
        }
        TEST_ASSERT_EQUAL_UINT(560, quadro.back().marca);
        TEST_ASSERT_EQUAL_UINT(0, quadro.back().espaco);
    };
    verificar({Protocolo::Nec, 0x34, 0xa2}, 0x5da2cb34);
    verificar({Protocolo::NecEstendido, 0x1234, 0xa2}, 0x5da21234);
    verificar({Protocolo::NecEstendido, 0x0034, 0xa2}, 0x5da20034);
}

void catalogos_tv_cabem_no_rmt() {
    using namespace Infravermelho::TvBGone;
    TEST_ASSERT_EQUAL_UINT(137, total(Regiao::Americas));
    TEST_ASSERT_EQUAL_UINT(138, total(Regiao::Europa));
    for (auto regiao : {Regiao::Americas, Regiao::Europa}) {
        bool temSinalSemPortadora = false;
        for (unsigned i = 0; i < total(regiao); ++i) {
            const auto sinal = onda(regiao, i);
            TEST_ASSERT_TRUE(sinal.pronto());
            TEST_ASSERT_TRUE(sinal.pulsos.front() & Onda::marca);
            temSinalSemPortadora |= sinal.frequencia == 0;
        }
        TEST_ASSERT_TRUE(temSinalSemPortadora);
        TEST_ASSERT_FALSE(onda(regiao, total(regiao)).pronto());
    }
}

void sequencia_tv_avanca_apos_intervalo_e_conclui() {
    using namespace Infravermelho::TvBGone;
    Sequencia sequencia;
    unsigned tentativas = 0;
    auto enviar = [&](unsigned posicao) {
        TEST_ASSERT_EQUAL_UINT(tentativas, posicao);
        ++tentativas;
        return true;
    };
    sequencia.iniciar(2, enviar);
    TEST_ASSERT_FALSE(sequencia.atualizar(0, Estado::Enviando, enviar));
    const uint32_t fim = UINT32_MAX - 1;
    TEST_ASSERT_TRUE(sequencia.atualizar(fim, Estado::Enviado, enviar));
    sequencia.atualizar(fim + 249, Estado::Enviado, enviar);
    TEST_ASSERT_EQUAL_UINT(1, tentativas);
    sequencia.atualizar(fim + 250, Estado::Enviado, enviar);
    TEST_ASSERT_EQUAL_UINT(2, tentativas);
    TEST_ASSERT_TRUE(sequencia.atualizar(300, Estado::Enviado, enviar));
    TEST_ASSERT_EQUAL_UINT(2, sequencia.enviados);
    TEST_ASSERT_TRUE(sequencia.fase == Sequencia::Fase::Concluida);
    TEST_ASSERT_FALSE(sequencia.atualizar(1000, Estado::Enviado, enviar));
}

void sequencia_tv_interrompe_em_cancelamento_ou_falha() {
    using namespace Infravermelho::TvBGone;
    Sequencia sequencia;
    auto enviar = [](unsigned posicao) { return posicao == 0; };
    sequencia.iniciar(2, enviar);
    TEST_ASSERT_TRUE(sequencia.atualizar(0, Estado::Enviado, enviar));
    TEST_ASSERT_TRUE(sequencia.cancelar());
    TEST_ASSERT_FALSE(sequencia.atualizar(250, Estado::Enviado, enviar));
    TEST_ASSERT_TRUE(sequencia.fase == Sequencia::Fase::Cancelada);
    sequencia.iniciar(2, enviar);
    TEST_ASSERT_TRUE(sequencia.atualizar(0, Estado::Enviado, enviar));
    TEST_ASSERT_TRUE(sequencia.atualizar(250, Estado::Enviado, enviar));
    TEST_ASSERT_TRUE(sequencia.fase == Sequencia::Fase::Falha);
    sequencia.iniciar(2, enviar);
    TEST_ASSERT_TRUE(sequencia.atualizar(0, Estado::Falha, enviar));
    TEST_ASSERT_TRUE(sequencia.fase == Sequencia::Fase::Falha);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(foco_da_grade);
    RUN_TEST(formulario_edita_e_valida_hex);
    RUN_TEST(confirmacao_exige_escolha_explicita);
    RUN_TEST(emissor_indisponivel_ou_ocupado_bloqueia_envio);
    RUN_TEST(emissor_conclui_cancela_expira_e_permite_tentar_de_novo);
    RUN_TEST(quadros_nec);
    RUN_TEST(TestePerfilIR::protocolos);
    RUN_TEST(TestePerfilIR::duracao_longa_ocupa_varias_posicoes);
    RUN_TEST(TestePerfilIR::nomes_dos_botoes);
    RUN_TEST(TestePerfilIR::perfil_preenche_os_botoes);
    RUN_TEST(TestePerfilIR::perfil_de_ar_guarda_os_sinais_brutos);
    RUN_TEST(TestePerfilIR::perfil_respeita_os_limites);
    RUN_TEST(TestePerfilIR::catalogo_filtra_e_ordena);
    RUN_TEST(TestePerfilIR::exemplos_do_cartao_sao_transmissiveis);
    RUN_TEST(catalogos_tv_cabem_no_rmt);
    RUN_TEST(sequencia_tv_avanca_apos_intervalo_e_conclui);
    RUN_TEST(sequencia_tv_interrompe_em_cancelamento_ou_falha);
    return UNITY_END();
}
