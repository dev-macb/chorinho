#include <unity.h>
#include <core/conectividade/RedeWifi.h>
#include <core/interface/Utf8.h>

using namespace Wifi;
using Estado = Conexao::Estado;

void setUp() {}
void tearDown() {}

static Rede rede(const std::string& nome, int rssi, Autenticacao autenticacao = Autenticacao::Wpa2, unsigned canal = 6) {
    return {nome, rssi, canal, autenticacao};
}

static void verificar(const Conexao& conexao, Estado estado, Falha falha) {
    TEST_ASSERT_EQUAL_INT(int(estado), int(conexao.estado()));
    TEST_ASSERT_EQUAL_INT(int(falha), int(conexao.falha()));
}

// Conexão que já passou pela primeira queda desde o boot.
static Conexao usada() {
    Conexao conexao;
    conexao.aoDesconectar(Falha::Outra);
    return conexao;
}

static Conexao conectada() {
    auto conexao = usada();
    conexao.iniciar(0);
    conexao.aoAssociar();
    conexao.aoReceberIp();
    return conexao;
}

void lista_vazia_e_redes_ocultas() {
    std::vector<Rede> redes;
    organizar(redes);
    TEST_ASSERT_EQUAL_UINT(0, redes.size());
    redes = {rede("", -30), rede(std::string(5, '\0'), -40), rede("Casa", -50)};
    organizar(redes);
    TEST_ASSERT_EQUAL_UINT(1, redes.size());
    TEST_ASSERT_EQUAL_STRING("Casa", redes[0].nome.c_str());
}

void lista_ordena_por_sinal_e_nome() {
    std::vector<Rede> redes = {rede("C", -70), rede("B", -50), rede("D", -40), rede("A", -50)};
    organizar(redes);
    std::string ordem;
    for (const auto& item : redes) ordem += item.nome;
    TEST_ASSERT_EQUAL_STRING("DABC", ordem.c_str());
}

void lista_une_pontos_da_mesma_rede() {
    std::vector<Rede> redes = {
        rede("Casa", -80, Autenticacao::Wpa2, 1), rede("Casa", -45, Autenticacao::Wpa2, 11),
        rede("Casa", -60, Autenticacao::Aberta, 3), rede("casa", -70)
    };
    organizar(redes);
    TEST_ASSERT_EQUAL_UINT(3, redes.size());
    TEST_ASSERT_EQUAL_INT(-45, redes[0].rssi);
    TEST_ASSERT_EQUAL_UINT(11, redes[0].canal);
    // Uma rede aberta com o mesmo nome continua separada.
    TEST_ASSERT_TRUE(redes[1].autenticacao == Autenticacao::Aberta);
    TEST_ASSERT_EQUAL_STRING("casa", redes[2].nome.c_str());
}

void lista_respeita_o_limite_depois_de_unir() {
    std::vector<Rede> redes;
    for (int i = 0; i < 32; ++i) redes.push_back(rede("Rede " + std::to_string(i), -40 - i));
    organizar(redes);
    TEST_ASSERT_EQUAL_UINT(32, redes.size());
    for (int i = 0; i < 20; ++i) redes.push_back(rede("Rede 0", -30));
    redes.push_back(rede("Fraca", -95));
    organizar(redes);
    TEST_ASSERT_EQUAL_UINT(limiteRedes, redes.size());
    TEST_ASSERT_EQUAL_INT(-30, redes[0].rssi);
    TEST_ASSERT_EQUAL_STRING("Rede 31", redes.back().nome.c_str());
}

void nome_legivel_preserva_utf8_e_troca_o_resto() {
    TEST_ASSERT_EQUAL_STRING("", Utf8::legivel("").c_str());
    TEST_ASSERT_EQUAL_STRING("Café 🐶", Utf8::legivel("Café 🐶").c_str());
    TEST_ASSERT_EQUAL_STRING("a?b?c", Utf8::legivel("a\nb\x7f" "c").c_str());
    TEST_ASSERT_EQUAL_STRING("a?b", Utf8::legivel(std::string("a\0b", 3)).c_str());
    TEST_ASSERT_EQUAL_STRING("?A", Utf8::legivel("\xff" "A").c_str());
    // Sequência cortada no fim e no meio do texto, forma longa e substituto.
    TEST_ASSERT_EQUAL_STRING("a?", Utf8::legivel("a\xc3").c_str());
    TEST_ASSERT_EQUAL_STRING("?b", Utf8::legivel("\xe2\x82" "b").c_str());
    TEST_ASSERT_EQUAL_STRING("??", Utf8::legivel("\xc0\x80").c_str());
    TEST_ASSERT_EQUAL_STRING("?", Utf8::legivel("\xed\xa0\x80").c_str());
}

void autenticacao_define_senha_e_compatibilidade() {
    for (auto tipo : {Autenticacao::Wpa2, Autenticacao::WpaWpa2, Autenticacao::Wpa3, Autenticacao::Wpa2Wpa3}) {
        TEST_ASSERT_TRUE(pedeSenha(tipo));
        TEST_ASSERT_NULL(incompatibilidade(tipo));
    }
    TEST_ASSERT_FALSE(pedeSenha(Autenticacao::Aberta));
    TEST_ASSERT_NULL(incompatibilidade(Autenticacao::Aberta));
    for (auto tipo : {Autenticacao::Wep, Autenticacao::Wpa, Autenticacao::Corporativa, Autenticacao::Outra}) {
        TEST_ASSERT_FALSE(pedeSenha(tipo));
        TEST_ASSERT_NOT_NULL(incompatibilidade(tipo));
    }
}

void senha_respeita_tamanho_e_caracteres() {
    TEST_ASSERT_FALSE(senhaValida(""));
    TEST_ASSERT_FALSE(senhaValida(std::string(7, 'a').c_str()));
    TEST_ASSERT_TRUE(senhaValida(std::string(8, 'a').c_str()));
    TEST_ASSERT_TRUE(senhaValida(std::string(63, 'a').c_str()));
    TEST_ASSERT_FALSE(senhaValida(std::string(64, 'a').c_str()));
    TEST_ASSERT_TRUE(senhaValida(" ~`!@#$ "));
    TEST_ASSERT_FALSE(senhaValida("senha\n123"));
    TEST_ASSERT_FALSE(senhaValida("ação1234"));
}

void rede_lembrada_valida_o_que_grava_e_le() {
    RedeLembrada lembrada;
    TEST_ASSERT_FALSE(lembrada.valida());
    TEST_ASSERT_TRUE(lembrada.montar(rede("Casa", -40), "senha123"));
    TEST_ASSERT_TRUE(lembrada.valida());
    TEST_ASSERT_EQUAL_STRING("Casa", lembrada.nome);
    TEST_ASSERT_EQUAL_STRING("senha123", lembrada.senha);
    TEST_ASSERT_TRUE(lembrada.montar(rede(std::string(32, 'n'), -40), std::string(63, 's').c_str()));
    TEST_ASSERT_TRUE(lembrada.valida());
    TEST_ASSERT_FALSE(lembrada.montar(rede(std::string(33, 'n'), -40), "senha123"));
    TEST_ASSERT_FALSE(lembrada.montar(rede("", -40), "senha123"));
    TEST_ASSERT_FALSE(lembrada.montar(rede("Casa", -40), "curta"));
    TEST_ASSERT_FALSE(lembrada.montar(rede("Casa", -40, Autenticacao::Aberta), "senha123"));

    // Conteúdo danificado na NVS: versão, nome e senha sem terminador.
    lembrada.montar(rede("Casa", -40), "senha123");
    lembrada.versao = 2;
    TEST_ASSERT_FALSE(lembrada.valida());
    lembrada.versao = RedeLembrada::versaoAtual;
    memset(lembrada.senha, 's', sizeof lembrada.senha);
    TEST_ASSERT_FALSE(lembrada.valida());
    lembrada.montar(rede("Casa", -40), "senha123");
    memset(lembrada.nome, 'n', sizeof lembrada.nome);
    TEST_ASSERT_FALSE(lembrada.valida());
}

void rede_lembrada_reconhece_so_redes_com_senha() {
    TEST_ASSERT_TRUE(mesmaRede("Casa", rede("Casa", -40)));
    TEST_ASSERT_TRUE(mesmaRede("Casa", rede("Casa", -40, Autenticacao::Wpa2Wpa3)));
    TEST_ASSERT_FALSE(mesmaRede("Casa", rede("Casa", -40, Autenticacao::Aberta)));
    TEST_ASSERT_FALSE(mesmaRede("Casa", rede("casa", -40)));
    TEST_ASSERT_FALSE(mesmaRede("", rede("", -40)));
}

void segredo_e_apagado_da_memoria() {
    char senha[] = "senha123";
    apagar(senha, sizeof senha);
    for (char c : senha) TEST_ASSERT_EQUAL_INT(0, c);
}

void conexao_conclui_e_desconecta() {
    Conexao conexao;
    verificar(conexao, Estado::Parada, Falha::Nenhuma);
    TEST_ASSERT_FALSE(conexao.encerrar(0));
    TEST_ASSERT_TRUE(conexao.iniciar(100));
    TEST_ASSERT_FALSE(conexao.iniciar(101));
    conexao.aoAssociar();
    verificar(conexao, Estado::Conectando, Falha::Nenhuma);
    conexao.aoReceberIp();
    verificar(conexao, Estado::Conectada, Falha::Nenhuma);
    TEST_ASSERT_FALSE(conexao.atualizar(100 + 10 * Conexao::prazoConexaoMs));
    TEST_ASSERT_TRUE(conexao.encerrar(300000));
    conexao.aoSair();
    verificar(conexao, Estado::Parada, Falha::Nenhuma);
}

void conexao_guarda_o_motivo_da_falha() {
    auto conexao = usada();
    conexao.iniciar(0);
    conexao.aoDesconectar(Falha::SenhaRecusada);
    verificar(conexao, Estado::Parada, Falha::SenhaRecusada);
    // Uma tentativa nova apaga o motivo anterior.
    TEST_ASSERT_TRUE(conexao.iniciar(10));
    verificar(conexao, Estado::Conectando, Falha::Nenhuma);

    conexao = conectada();
    conexao.aoDesconectar(Falha::RedeAusente);
    verificar(conexao, Estado::Parada, Falha::Perdida);
}

void conexao_expira_no_prazo() {
    // O início perto do limite confere o estouro de millis().
    const uint32_t inicio = UINT32_MAX - 1000;
    for (bool associada : {false, true}) {
        auto conexao = usada();
        conexao.iniciar(inicio);
        if (associada) conexao.aoAssociar();
        TEST_ASSERT_FALSE(conexao.atualizar(inicio + Conexao::prazoConexaoMs - 1));
        const uint32_t fim = inicio + Conexao::prazoConexaoMs;
        const Falha falha = associada ? Falha::SemIp : Falha::TempoEsgotado;
        TEST_ASSERT_TRUE(conexao.atualizar(fim));
        verificar(conexao, Estado::Encerrando, falha);
        TEST_ASSERT_FALSE(conexao.atualizar(fim));
        conexao.aoDesconectar(Falha::Outra);
        verificar(conexao, Estado::Parada, falha);
    }
}

void conexao_ignora_eventos_atrasados() {
    auto conexao = usada();
    conexao.iniciar(0);
    TEST_ASSERT_TRUE(conexao.encerrar(50));
    TEST_ASSERT_FALSE(conexao.encerrar(51));
    conexao.aoAssociar();
    conexao.aoReceberIp();
    verificar(conexao, Estado::Encerrando, Falha::Nenhuma);
    // A nova tentativa espera a confirmação do cancelamento.
    TEST_ASSERT_FALSE(conexao.iniciar(60));
    conexao.aoDesconectar(Falha::SenhaRecusada);
    verificar(conexao, Estado::Parada, Falha::Nenhuma);
    conexao.aoReceberIp();
    conexao.aoDesconectar(Falha::SenhaRecusada);
    verificar(conexao, Estado::Parada, Falha::Nenhuma);
    TEST_ASSERT_TRUE(conexao.iniciar(70));
}

void encerramento_sem_resposta_libera_nova_tentativa() {
    auto conexao = conectada();
    conexao.encerrar(100);
    TEST_ASSERT_FALSE(conexao.atualizar(100 + Conexao::prazoEncerramentoMs - 1));
    TEST_ASSERT_FALSE(conexao.iniciar(100 + Conexao::prazoEncerramentoMs - 1));
    TEST_ASSERT_FALSE(conexao.atualizar(100 + Conexao::prazoEncerramentoMs));
    verificar(conexao, Estado::Parada, Falha::Nenhuma);
    TEST_ASSERT_TRUE(conexao.iniciar(3000));
}

void primeira_queda_espera_a_repeticao_do_sdk() {
    Conexao tentando;
    tentando.iniciar(0);
    tentando.aoAssociar();
    TEST_ASSERT_FALSE(tentando.aoDesconectar(Falha::SenhaRecusada));
    verificar(tentando, Estado::Conectando, Falha::Nenhuma);
    TEST_ASSERT_TRUE(tentando.aoDesconectar(Falha::SenhaRecusada));
    verificar(tentando, Estado::Parada, Falha::SenhaRecusada);

    // Com a tentativa cancelada, a repetição é interrompida e o fim continua pendente.
    Conexao cancelada;
    cancelada.iniciar(0);
    cancelada.encerrar(10);
    TEST_ASSERT_TRUE(cancelada.aoDesconectar(Falha::Outra));
    verificar(cancelada, Estado::Encerrando, Falha::Nenhuma);
    cancelada.aoSair();
    verificar(cancelada, Estado::Parada, Falha::Nenhuma);

    // Uma rede que cai não volta sozinha, nem na primeira vez.
    Conexao caiu;
    caiu.iniciar(0);
    caiu.aoReceberIp();
    TEST_ASSERT_TRUE(caiu.aoDesconectar(Falha::Outra));
    verificar(caiu, Estado::Parada, Falha::Perdida);
}

void saida_da_rede_anterior_nao_derruba_a_tentativa() {
    auto conexao = usada();
    conexao.iniciar(0);
    conexao.aoSair();
    verificar(conexao, Estado::Conectando, Falha::Nenhuma);
}

void abortar_para_na_hora_com_o_motivo() {
    auto conexao = conectada();
    conexao.abortar(Falha::Nenhuma);
    verificar(conexao, Estado::Parada, Falha::Nenhuma);
    conexao.iniciar(0);
    conexao.abortar(Falha::Radio);
    verificar(conexao, Estado::Parada, Falha::Radio);
    TEST_ASSERT_TRUE(conexao.iniciar(1));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(lista_vazia_e_redes_ocultas);
    RUN_TEST(lista_ordena_por_sinal_e_nome);
    RUN_TEST(lista_une_pontos_da_mesma_rede);
    RUN_TEST(lista_respeita_o_limite_depois_de_unir);
    RUN_TEST(nome_legivel_preserva_utf8_e_troca_o_resto);
    RUN_TEST(autenticacao_define_senha_e_compatibilidade);
    RUN_TEST(senha_respeita_tamanho_e_caracteres);
    RUN_TEST(rede_lembrada_valida_o_que_grava_e_le);
    RUN_TEST(rede_lembrada_reconhece_so_redes_com_senha);
    RUN_TEST(segredo_e_apagado_da_memoria);
    RUN_TEST(conexao_conclui_e_desconecta);
    RUN_TEST(conexao_guarda_o_motivo_da_falha);
    RUN_TEST(conexao_expira_no_prazo);
    RUN_TEST(conexao_ignora_eventos_atrasados);
    RUN_TEST(encerramento_sem_resposta_libera_nova_tentativa);
    RUN_TEST(primeira_queda_espera_a_repeticao_do_sdk);
    RUN_TEST(saida_da_rede_anterior_nao_derruba_a_tentativa);
    RUN_TEST(abortar_para_na_hora_com_o_motivo);
    return UNITY_END();
}
