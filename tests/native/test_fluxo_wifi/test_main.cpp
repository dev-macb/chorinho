#include <unity.h>
#include <core/conectividade/FluxoWifi.h>

using namespace Wifi;
using Menu::Acao;
using Estado = Conexao::Estado;

// Rádio, NVS e campo de senha simulados. As regras da conexão são as mesmas do firmware.
struct Simulado {
    struct Ponto { Rede rede; std::string senha; bool daIp; };

    std::vector<Ponto> aoAlcance;
    std::vector<Rede> achadas;
    Conexao conexao;
    uint32_t agora = 0;
    std::string campo, nomeSalvo, senhaSalva, senhaUsada;
    Rede atual{"", 0, 0, Autenticacao::Aberta};
    bool buscaInicia = true, buscaTermina = true, nvsFunciona = true, driverResponde = true;
    bool pendente = false, saida = false;
    unsigned buscas = 0, tentativas = 0;

    // Busca
    bool iniciarBusca() {
        ++buscas;
        achadas.clear();
        return buscaInicia;
    }
    EstadoBusca atualizarBusca() {
        if (!buscaTermina) return EstadoBusca::Buscando;
        for (const auto& ponto : aoAlcance) achadas.push_back(ponto.rede);
        organizar(achadas);
        return EstadoBusca::Concluida;
    }
    void fecharBusca() { achadas.clear(); }
    const std::vector<Rede>& redes() const { return achadas; }

    // Conexão
    Estado estado() const { return conexao.estado(); }
    Falha falha() const { return conexao.falha(); }
    bool conectadaA(const Rede& rede) const { return estado() == Estado::Conectada && rede.nome == atual.nome; }
    void tentar(const Rede& rede, const std::string& senha) {
        if (!conexao.iniciar(agora)) return;
        atual = rede;
        senhaUsada = senha;
        pendente = true;
        ++tentativas;
    }
    void conectar(const Rede& rede) { tentar(rede, campo); }
    bool conectarLembrada(const Rede& rede) {
        if (!nvsFunciona || !mesmaRede(nomeSalvo, rede)) return false;
        tentar(rede, senhaSalva);
        return true;
    }
    void desconectar() {
        if (conexao.encerrar(agora)) saida = true;
    }

    // Rede lembrada
    void carregarLembrada() {}
    const std::string& nomeLembrado() const { return nomeSalvo; }
    bool lembrar() {
        if (!nvsFunciona) return false;
        nomeSalvo = atual.nome;
        senhaSalva = senhaUsada;
        return true;
    }
    bool esquecer() {
        if (!nvsFunciona) return false;
        nomeSalvo.clear();
        senhaSalva.clear();
        return true;
    }

    void limparSenha() { campo.clear(); }
    void abrirSenha() { campo.clear(); }

    // Entrega ao loop o que o driver faria em 100 ms.
    void passar() {
        agora += 100;
        if (driverResponde && saida) {
            saida = false;
            conexao.aoSair();
        } else if (driverResponde && pendente && estado() == Estado::Conectando) responder();
        if (conexao.atualizar(agora)) saida = true;
    }

    void responder() {
        const Ponto* ponto = nullptr;
        for (const auto& item : aoAlcance) if (item.rede.nome == atual.nome) ponto = &item;
        const bool recusada = ponto && pedeSenha(ponto->rede.autenticacao) && ponto->senha != senhaUsada;
        if (!ponto || recusada) {
            // Na primeira falha desde o boot, o SDK repete e a resposta seguinte é a definitiva.
            conexao.aoDesconectar(ponto ? Falha::SenhaRecusada : Falha::RedeAusente);
            pendente = estado() == Estado::Conectando;
            return;
        }
        pendente = false;
        conexao.aoAssociar();
        if (ponto->daIp) conexao.aoReceberIp();
    }

    void cairRede() { conexao.aoDesconectar(Falha::Outra); }
};

using Tela = Fluxo<Simulado>;
using Vista = Tela::Vista;

struct Bancada {
    Simulado radio;
    Tela tela{radio};

    Bancada() {
        radio.aoAlcance = {
            {{"Casa", -40, 6, Autenticacao::Wpa2}, "senha123", true},
            {{"Praca", -60, 1, Autenticacao::Aberta}, "", true},
            {{"Escritorio", -80, 11, Autenticacao::Corporativa}, "", true}
        };
    }

    void passar(unsigned vezes = 5) {
        while (vezes--) {
            radio.passar();
            tela.atualizar(radio.agora);
        }
    }
    bool acao(Acao acao) { return tela.tratar(acao, radio.agora); }
    void abrir() {
        tela.abrir(radio.agora);
        passar();
    }
    void escolher(unsigned linha) {
        while (tela.linha() != linha) acao(Acao::Baixo);
        acao(Acao::Confirmar);
    }
    bool digitar(const char* senha) {
        radio.campo = senha;
        return tela.confirmarSenha(radio.campo.c_str());
    }
    // Conecta à rede Casa e para na pergunta.
    void conectarCasa() {
        abrir();
        escolher(1);
        acao(Acao::Confirmar);
        digitar("senha123");
        passar();
    }
    void responder(bool sim) {
        if (sim) acao(Acao::Direita);
        acao(Acao::Confirmar);
    }
};

static void verificar(const Tela& tela, Vista vista) {
    TEST_ASSERT_EQUAL_INT(int(vista), int(tela.vista()));
}

void setUp() {}
void tearDown() {}

void busca_mostra_redes_e_percorre_a_lista() {
    Bancada b;
    b.tela.abrir(0);
    TEST_ASSERT_TRUE(b.tela.aberta());
    TEST_ASSERT_TRUE(b.tela.buscando());
    TEST_ASSERT_FALSE(b.acao(Acao::Baixo));
    b.passar();
    TEST_ASSERT_FALSE(b.tela.buscando());
    TEST_ASSERT_EQUAL_UINT(4, b.tela.totalLinhas());
    b.acao(Acao::Cima);
    TEST_ASSERT_EQUAL_UINT(3, b.tela.linha());
    b.acao(Acao::Baixo);
    TEST_ASSERT_EQUAL_UINT(0, b.tela.linha());
    b.acao(Acao::Confirmar);
    TEST_ASSERT_TRUE(b.tela.buscando());
    b.passar();
    TEST_ASSERT_EQUAL_UINT(2, b.radio.buscas);
}

void busca_falha_fica_vazia_ou_e_cancelada() {
    Bancada b;
    b.radio.buscaInicia = false;
    b.abrir();
    TEST_ASSERT_TRUE(b.tela.buscaFalhou());
    TEST_ASSERT_EQUAL_UINT(1, b.tela.totalLinhas());
    TEST_ASSERT_FALSE(b.acao(Acao::Baixo));
    b.radio.buscaInicia = true;
    b.radio.aoAlcance.clear();
    b.acao(Acao::Confirmar);
    b.passar();
    TEST_ASSERT_FALSE(b.tela.buscaFalhou());
    TEST_ASSERT_EQUAL_UINT(1, b.tela.totalLinhas());
    b.radio.buscaTermina = false;
    b.acao(Acao::Confirmar);
    b.passar();
    TEST_ASSERT_TRUE(b.tela.buscando());
    TEST_ASSERT_TRUE(b.acao(Acao::Voltar));
    TEST_ASSERT_FALSE(b.tela.aberta());
}

void rede_incompativel_nao_conecta() {
    Bancada b;
    b.abrir();
    b.escolher(3);
    verificar(b.tela, Vista::Detalhes);
    TEST_ASSERT_FALSE(b.acao(Acao::Confirmar));
    TEST_ASSERT_EQUAL_UINT(0, b.radio.tentativas);
    b.acao(Acao::Voltar);
    verificar(b.tela, Vista::Redes);
    TEST_ASSERT_EQUAL_UINT(3, b.tela.linha());
}

void rede_aberta_conecta_sem_senha_nem_pergunta() {
    Bancada b;
    b.abrir();
    b.escolher(2);
    b.acao(Acao::Confirmar);
    verificar(b.tela, Vista::Conectando);
    b.passar();
    verificar(b.tela, Vista::Conexao);
    TEST_ASSERT_TRUE(b.tela.conectada());
    TEST_ASSERT_FALSE(b.tela.haLembrada());
}

void senha_curta_nao_inicia_a_conexao() {
    Bancada b;
    b.abrir();
    b.escolher(1);
    b.acao(Acao::Confirmar);
    TEST_ASSERT_TRUE(b.tela.digitando());
    TEST_ASSERT_FALSE(b.digitar("curta"));
    TEST_ASSERT_NOT_NULL(b.tela.aviso());
    verificar(b.tela, Vista::Senha);
    TEST_ASSERT_EQUAL_UINT(0, b.radio.tentativas);
}

void senha_errada_volta_ao_campo_vazio() {
    Bancada b;
    b.abrir();
    b.escolher(1);
    b.acao(Acao::Confirmar);
    // A primeira falha desde o boot passa pela repetição do SDK. A segunda, não.
    for (int i = 0; i < 2; ++i) {
        TEST_ASSERT_TRUE(b.digitar("errada123"));
        b.passar();
        verificar(b.tela, Vista::Senha);
        TEST_ASSERT_EQUAL_STRING(descrever(Falha::SenhaRecusada), b.tela.aviso());
        TEST_ASSERT_EQUAL_STRING("", b.radio.campo.c_str());
    }
    b.digitar("senha123");
    b.passar();
    verificar(b.tela, Vista::Lembrar);
    TEST_ASSERT_EQUAL_STRING("", b.radio.campo.c_str());
}

void falhas_da_rede_voltam_aos_detalhes_com_o_motivo() {
    Bancada b;
    b.abrir();
    b.escolher(2);
    b.radio.aoAlcance.erase(b.radio.aoAlcance.begin() + 1);
    b.acao(Acao::Confirmar);
    b.passar();
    verificar(b.tela, Vista::Detalhes);
    TEST_ASSERT_EQUAL_STRING(descrever(Falha::RedeAusente), b.tela.aviso());

    Bancada semIp;
    semIp.radio.aoAlcance[1].daIp = false;
    semIp.abrir();
    semIp.escolher(2);
    semIp.acao(Acao::Confirmar);
    semIp.passar(Conexao::prazoConexaoMs / 100 + 5);
    verificar(semIp.tela, Vista::Detalhes);
    TEST_ASSERT_EQUAL_STRING(descrever(Falha::SemIp), semIp.tela.aviso());
}

void cancelar_libera_uma_nova_tentativa() {
    Bancada b;
    b.abrir();
    b.escolher(1);
    b.acao(Acao::Confirmar);
    b.radio.driverResponde = false;
    b.digitar("senha123");
    b.passar();
    verificar(b.tela, Vista::Conectando);
    b.acao(Acao::Voltar);
    verificar(b.tela, Vista::Detalhes);
    TEST_ASSERT_NULL(b.tela.aviso());
    // A nova tentativa espera o driver, e o prazo vale se ele não responder.
    b.acao(Acao::Confirmar);
    b.digitar("senha123");
    b.passar();
    TEST_ASSERT_EQUAL_UINT(1, b.radio.tentativas);
    b.passar(Conexao::prazoEncerramentoMs / 100);
    TEST_ASSERT_EQUAL_UINT(2, b.radio.tentativas);
    b.radio.driverResponde = true;
    b.passar();
    verificar(b.tela, Vista::Lembrar);
}

void trocar_de_rede_encerra_a_anterior() {
    Bancada b;
    b.conectarCasa();
    b.responder(false);
    b.acao(Acao::Confirmar);
    b.passar();
    b.escolher(2);
    b.acao(Acao::Confirmar);
    b.passar();
    verificar(b.tela, Vista::Conexao);
    TEST_ASSERT_EQUAL_STRING("Praca", b.radio.atual.nome.c_str());
    TEST_ASSERT_TRUE(b.tela.conectada());
}

void sair_mantem_a_conexao_e_desconectar_volta_a_buscar() {
    Bancada b;
    b.conectarCasa();
    b.responder(false);
    verificar(b.tela, Vista::Conexao);
    b.acao(Acao::Voltar);
    TEST_ASSERT_FALSE(b.tela.aberta());
    b.passar();
    TEST_ASSERT_TRUE(b.tela.conectada());
    b.tela.abrir(b.radio.agora);
    verificar(b.tela, Vista::Conexao);
    b.acao(Acao::Baixo);
    TEST_ASSERT_EQUAL_UINT(Tela::Desconectar, b.tela.opcao());
    b.acao(Acao::Confirmar);
    TEST_ASSERT_TRUE(b.tela.buscando());
    b.passar();
    TEST_ASSERT_FALSE(b.tela.conectada());
    TEST_ASSERT_FALSE(b.tela.buscando());
}

void queda_atualiza_a_tela_e_nao_reconecta() {
    Bancada b;
    b.conectarCasa();
    b.responder(false);
    b.acao(Acao::Baixo);
    b.radio.cairRede();
    TEST_ASSERT_TRUE(b.tela.atualizar(b.radio.agora));
    TEST_ASSERT_EQUAL_UINT(Tela::NovaBusca, b.tela.opcao());
    TEST_ASSERT_EQUAL_INT(int(Falha::Perdida), int(b.radio.falha()));
    TEST_ASSERT_FALSE(b.acao(Acao::Baixo));
    b.passar(50);
    TEST_ASSERT_EQUAL_UINT(1, b.radio.tentativas);
}

void queda_durante_a_pergunta_nao_lembra() {
    Bancada b;
    b.conectarCasa();
    verificar(b.tela, Vista::Lembrar);
    b.radio.cairRede();
    b.passar(1);
    verificar(b.tela, Vista::Conexao);
    TEST_ASSERT_FALSE(b.tela.haLembrada());
}

void sinal_e_atualizado_no_intervalo() {
    Bancada b;
    b.conectarCasa();
    b.responder(false);
    const uint32_t inicio = b.radio.agora;
    TEST_ASSERT_FALSE(b.tela.atualizar(inicio + Tela::intervaloSinalMs - 1));
    TEST_ASSERT_TRUE(b.tela.atualizar(inicio + Tela::intervaloSinalMs));
    TEST_ASSERT_FALSE(b.tela.atualizar(inicio + Tela::intervaloSinalMs + 1));
}

void lembrar_so_com_confirmacao() {
    Bancada b;
    b.conectarCasa();
    TEST_ASSERT_FALSE(b.tela.confirma());
    b.responder(false);
    TEST_ASSERT_FALSE(b.tela.haLembrada());

    Bancada sim;
    sim.conectarCasa();
    sim.radio.nvsFunciona = false;
    sim.responder(true);
    verificar(sim.tela, Vista::Lembrar);
    TEST_ASSERT_NOT_NULL(sim.tela.aviso());
    sim.radio.nvsFunciona = true;
    sim.acao(Acao::Confirmar);
    verificar(sim.tela, Vista::Conexao);
    TEST_ASSERT_EQUAL_STRING("Casa", sim.radio.nomeSalvo.c_str());
}

void lembrada_conecta_sem_digitar() {
    Bancada b;
    b.radio.nomeSalvo = "Casa";
    b.radio.senhaSalva = "senha123";
    b.abrir();
    TEST_ASSERT_EQUAL_UINT(0, b.radio.tentativas);
    b.escolher(1);
    TEST_ASSERT_TRUE(b.tela.lembrada(b.tela.escolhida()));
    b.acao(Acao::Confirmar);
    b.passar();
    verificar(b.tela, Vista::Conexao);
}

void senha_lembrada_recusada_so_muda_se_o_usuario_aceitar() {
    Bancada b;
    b.radio.nomeSalvo = "Casa";
    b.radio.senhaSalva = "antiga123";
    b.abrir();
    b.escolher(1);
    b.acao(Acao::Confirmar);
    b.passar();
    verificar(b.tela, Vista::Senha);
    TEST_ASSERT_EQUAL_STRING("antiga123", b.radio.senhaSalva.c_str());
    b.digitar("senha123");
    b.passar();
    verificar(b.tela, Vista::Lembrar);
    TEST_ASSERT_EQUAL_STRING("antiga123", b.radio.senhaSalva.c_str());
    b.responder(true);
    TEST_ASSERT_EQUAL_STRING("senha123", b.radio.senhaSalva.c_str());
}

void lembrada_ilegivel_pede_a_senha() {
    Bancada b;
    b.radio.nomeSalvo = "Casa";
    b.radio.nvsFunciona = false;
    b.abrir();
    b.escolher(1);
    b.acao(Acao::Confirmar);
    b.passar();
    verificar(b.tela, Vista::Senha);
    TEST_ASSERT_NOT_NULL(b.tela.aviso());
}

void esquecer_pede_confirmacao_e_remove_a_linha() {
    Bancada b;
    b.radio.nomeSalvo = "Longe";
    b.abrir();
    TEST_ASSERT_EQUAL_UINT(5, b.tela.totalLinhas());
    TEST_ASSERT_TRUE(b.tela.emEsquecer(4));
    b.escolher(4);
    verificar(b.tela, Vista::Esquecer);
    b.responder(false);
    TEST_ASSERT_TRUE(b.tela.haLembrada());
    TEST_ASSERT_EQUAL_UINT(4, b.tela.linha());
    b.acao(Acao::Confirmar);
    b.responder(true);
    verificar(b.tela, Vista::Redes);
    TEST_ASSERT_FALSE(b.tela.haLembrada());
    TEST_ASSERT_EQUAL_UINT(0, b.tela.linha());

    // Sem redes ao alcance, a opção continua disponível.
    Bancada vazia;
    vazia.radio.nomeSalvo = "Longe";
    vazia.radio.aoAlcance.clear();
    vazia.abrir();
    TEST_ASSERT_TRUE(vazia.tela.emEsquecer(1));
}

void bloqueio_descarta_a_senha_em_digitacao() {
    Bancada b;
    b.abrir();
    b.escolher(1);
    b.acao(Acao::Confirmar);
    b.radio.campo = "senha";
    b.tela.suspender();
    verificar(b.tela, Vista::Detalhes);
    TEST_ASSERT_EQUAL_STRING("", b.radio.campo.c_str());
    TEST_ASSERT_FALSE(b.tela.digitando());
    // Uma conexão em andamento continua.
    b.acao(Acao::Confirmar);
    b.digitar("senha123");
    b.tela.suspender();
    b.passar();
    verificar(b.tela, Vista::Lembrar);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(busca_mostra_redes_e_percorre_a_lista);
    RUN_TEST(busca_falha_fica_vazia_ou_e_cancelada);
    RUN_TEST(rede_incompativel_nao_conecta);
    RUN_TEST(rede_aberta_conecta_sem_senha_nem_pergunta);
    RUN_TEST(senha_curta_nao_inicia_a_conexao);
    RUN_TEST(senha_errada_volta_ao_campo_vazio);
    RUN_TEST(falhas_da_rede_voltam_aos_detalhes_com_o_motivo);
    RUN_TEST(cancelar_libera_uma_nova_tentativa);
    RUN_TEST(trocar_de_rede_encerra_a_anterior);
    RUN_TEST(sair_mantem_a_conexao_e_desconectar_volta_a_buscar);
    RUN_TEST(queda_atualiza_a_tela_e_nao_reconecta);
    RUN_TEST(queda_durante_a_pergunta_nao_lembra);
    RUN_TEST(sinal_e_atualizado_no_intervalo);
    RUN_TEST(lembrar_so_com_confirmacao);
    RUN_TEST(lembrada_conecta_sem_digitar);
    RUN_TEST(senha_lembrada_recusada_so_muda_se_o_usuario_aceitar);
    RUN_TEST(lembrada_ilegivel_pede_a_senha);
    RUN_TEST(esquecer_pede_confirmacao_e_remove_a_linha);
    RUN_TEST(bloqueio_descarta_a_senha_em_digitacao);
    return UNITY_END();
}
