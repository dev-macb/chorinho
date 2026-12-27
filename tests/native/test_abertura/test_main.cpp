#include "../../src/ui/telas/bloqueio/Cena.h"
#include <core/interface/SequenciaAbertura.h>
#include <unity.h>
#include <core/bloqueio/Disfarce.h>

using Abertura::Etapa;
using Abertura::etapaEm;

void setUp() {}
void tearDown() {}

void teste_banner_inverte_uma_vez_por_130_ms() {
    TEST_ASSERT_TRUE(etapaEm(0) == Etapa::Banner);
    TEST_ASSERT_TRUE(etapaEm(449) == Etapa::Banner);
    TEST_ASSERT_TRUE(etapaEm(450) == Etapa::Invertido);
    TEST_ASSERT_TRUE(etapaEm(579) == Etapa::Invertido);
    TEST_ASSERT_TRUE(etapaEm(580) == Etapa::Banner);
}

void teste_corrida_dura_duas_voltas() {
    TEST_ASSERT_TRUE(etapaEm(759) == Etapa::Banner);
    TEST_ASSERT_TRUE(etapaEm(760) == Etapa::Cachorro);
    TEST_ASSERT_TRUE(etapaEm(1860) == Etapa::Cachorro);
    TEST_ASSERT_TRUE(etapaEm(2959) == Etapa::Cachorro);
    TEST_ASSERT_TRUE(etapaEm(2960) == Etapa::Concluida);
}

void teste_atualizacao_atrasada_nao_reinicia_abertura() {
    TEST_ASSERT_TRUE(etapaEm(5000) == Etapa::Concluida);
}

void teste_disfarce_bloqueia_teclas_ate_soltar() {
    using Bloqueio::Evento;
    Bloqueio::Controle controle;
    TEST_ASSERT_TRUE(controle.atualizar(0, false, false) == Evento::Menu);
    TEST_ASSERT_TRUE(controle.atualizar(10, true, false) == Evento::Entrar);
    TEST_ASSERT_TRUE(controle.atualizar(50, false, true) == Evento::Animar);
    TEST_ASSERT_TRUE(controle.atualizar(80, true, true) == Evento::Sair);
    TEST_ASSERT_TRUE(controle.atualizar(90, false, true) == Evento::Aguardar);
    TEST_ASSERT_TRUE(controle.atualizar(100, false, false) == Evento::Menu);
    TEST_ASSERT_TRUE(controle.atualizar(110, false, true) == Evento::Menu);
}

void teste_animacao_continua_com_estouro_do_relogio() {
    Bloqueio::Controle controle;
    controle.atualizar(UINT32_MAX - 19, true, false);
    controle.atualizar(20, false, false);
    TEST_ASSERT_EQUAL_UINT32(40, controle.instante());
    controle.atualizar(63980, false, false);
    TEST_ASSERT_EQUAL_UINT32(64000, controle.instante());
}

void teste_aviso_preserva_bloqueio() {
    using Bloqueio::Evento;
    Bloqueio::Controle controle;
    controle.iniciar(100, true);
    TEST_ASSERT_TRUE(controle.atualizar(150, false, false) == Evento::Animar);
    TEST_ASSERT_TRUE(controle.atualizar(200, true, true, true) == Evento::Aviso);
    TEST_ASSERT_TRUE(controle.atualizar(1200, false, true, true) == Evento::Aviso);
    TEST_ASSERT_TRUE(controle.bloqueado());
    TEST_ASSERT_EQUAL_UINT32(50, controle.instante());
    TEST_ASSERT_TRUE(controle.atualizar(1210, false, false) == Evento::Animar);
    TEST_ASSERT_EQUAL_UINT32(60, controle.instante());
    TEST_ASSERT_TRUE(controle.atualizar(1220, true, true) == Evento::Sair);
    TEST_ASSERT_TRUE(controle.atualizar(1230, false, true) == Evento::Aguardar);
    TEST_ASSERT_TRUE(controle.atualizar(1240, false, false) == Evento::Menu);
}

void teste_animacao_pausa_com_tela_apagada() {
    using Bloqueio::Evento;
    Bloqueio::Controle controle;
    controle.iniciar(0, true);
    TEST_ASSERT_TRUE(controle.atualizar(14990, false, false) == Evento::Animar);
    controle.pausar(15000);
    controle.pausar(90000);
    TEST_ASSERT_TRUE(controle.bloqueado());
    TEST_ASSERT_EQUAL_UINT32(14990, controle.instante());
    TEST_ASSERT_TRUE(controle.atualizar(90010, false, false) == Evento::Animar);
    TEST_ASSERT_EQUAL_UINT32(15000, controle.instante());
}

void teste_bloqueio_inicial() {
    using Bloqueio::Evento;
    Bloqueio::Controle controle;
    controle.iniciar(5000, true);
    TEST_ASSERT_TRUE(controle.bloqueado());
    TEST_ASSERT_TRUE(controle.atualizar(5010, false, true) == Evento::Animar);
    TEST_ASSERT_EQUAL_UINT(10, controle.instante());
    TEST_ASSERT_TRUE(controle.atualizar(5050, true, false) == Evento::Sair);
    controle.iniciar(9000, false);
    TEST_ASSERT_TRUE(controle.atualizar(9010, false, false) == Evento::Menu);
    TEST_ASSERT_TRUE(controle.atualizar(9020, true, false) == Evento::Entrar);
}

using Bloqueio::Item;
using Bloqueio::Motor;
using Bloqueio::Pilha;
using Bloqueio::Sinais;

static void avancar(Motor& m, float segundos) {
    for (int i = 0; i < int(segundos / Bloqueio::dt); ++i) m.passo();
}

// Avança até o ciclo da cena pedida. Falha se ela não vier em dois minutos.
static void aguardarCena(Motor& m, Item item) {
    for (int i = 0; i < 3000 && !(m.cena() == item && m.emCiclo()); ++i) m.passo();
    TEST_ASSERT_TRUE(m.cena() == item && m.emCiclo());
}

void teste_bateria_baixa_tem_histerese() {
    using Bloqueio::bateriaBaixa;
    TEST_ASSERT_FALSE(bateriaBaixa(false, 16, false));
    TEST_ASSERT_TRUE(bateriaBaixa(false, 15, false));
    TEST_ASSERT_TRUE(bateriaBaixa(true, 19, false));
    TEST_ASSERT_FALSE(bateriaBaixa(true, 20, false));
    TEST_ASSERT_FALSE(bateriaBaixa(true, 5, true));
    TEST_ASSERT_TRUE(bateriaBaixa(true, -1, false));
    TEST_ASSERT_FALSE(bateriaBaixa(false, -1, false));
}

void teste_indicio_de_carga_preserva_aviso_de_bateria_baixa() {
    Motor m;
    Sinais sinais{};
    sinais.nivel = 12;
    sinais.indicioCarga = true;
    m.notificar(sinais);
    TEST_ASSERT_TRUE(m.notificacoes().ativa(Item::Carregando));
    TEST_ASSERT_TRUE(m.notificacoes().ativa(Item::Baixa));
    sinais.carregando = true;
    m.notificar(sinais);
    TEST_ASSERT_FALSE(m.notificacoes().ativa(Item::Baixa));
}

void teste_pilha_prioriza_nova_e_bateria_baixa() {
    Pilha p;
    TEST_ASSERT_TRUE(p.proxima(Item::Livre) == Item::Livre);
    p.definir(Item::Sd, true);
    p.definir(Item::Wifi, true);
    p.definir(Item::Wifi, true);
    TEST_ASSERT_EQUAL_UINT(2, p.quantidade());
    TEST_ASSERT_TRUE(p.proxima(Item::Livre) == Item::Wifi);
    p.definir(Item::Relogio, true);
    p.definir(Item::Baixa, true);

    const Item ordem[] = {Item::Baixa, Item::Relogio, Item::Wifi, Item::Sd, Item::Baixa,
                          Item::Relogio, Item::Wifi, Item::Baixa, Item::Sd};
    Item atual = Item::Livre;
    for (const Item esperado : ordem) {
        atual = p.proxima(atual);
        TEST_ASSERT_EQUAL_INT(int(esperado), int(atual));
        p.iniciarCena();
        p.contarVez(atual);
    }
}

void teste_pilha_troca_no_fim_do_tempo_ou_com_nova() {
    Pilha p;
    TEST_ASSERT_FALSE(p.pedeTroca(Item::Livre, 1000));
    p.definir(Item::Sd, true);
    TEST_ASSERT_TRUE(p.pedeTroca(Item::Livre, 0));
    p.iniciarCena();
    p.contarVez(Item::Sd);
    TEST_ASSERT_FALSE(p.pedeTroca(Item::Sd, 9.9f));
    TEST_ASSERT_TRUE(p.pedeTroca(Item::Sd, 10));
    // Com um só item, a cena se alterna com a rotina livre.
    TEST_ASSERT_TRUE(p.proxima(Item::Sd) == Item::Livre);
    TEST_ASSERT_FALSE(p.pedeTroca(Item::Livre, 7.9f));
    TEST_ASSERT_TRUE(p.pedeTroca(Item::Livre, 8));
    p.definir(Item::Bluetooth, true);
    TEST_ASSERT_TRUE(p.pedeTroca(Item::Sd, 1));
    p.definir(Item::Bluetooth, false);
    TEST_ASSERT_FALSE(p.pedeTroca(Item::Sd, 1));
    p.definir(Item::Sd, false);
    TEST_ASSERT_TRUE(p.pedeTroca(Item::Sd, 1));
    TEST_ASSERT_EQUAL_UINT(0, p.quantidade());
}

void teste_cenas_seguem_os_sinais() {
    Motor m;
    Sinais s{};
    s.nivel = 80;
    m.notificar(s);
    avancar(m, 5);
    TEST_ASSERT_TRUE(m.cena() == Item::Livre);
    TEST_ASSERT_EQUAL_UINT8(0, m.icones());

    s.sd = true;
    m.notificar(s);
    aguardarCena(m, Item::Sd);
    TEST_ASSERT_EQUAL_UINT8(1, m.icones());
    avancar(m, 2);
    TEST_ASSERT_EQUAL_FLOAT(1, m.deitar);
    s.operando = true;
    m.notificar(s);
    avancar(m, 4);
    TEST_ASSERT_EQUAL_FLOAT(1, m.cava);
    TEST_ASSERT_EQUAL_FLOAT(0, m.deitar);

    s.sd = s.operando = false;
    s.wifi = true;
    m.notificar(s);
    aguardarCena(m, Item::Wifi);
    TEST_ASSERT_EQUAL_FLOAT(1, m.sentar);
    TEST_ASSERT_EQUAL_FLOAT(0, m.osso);

    s.nivel = 12;
    m.notificar(s);
    TEST_ASSERT_TRUE(m.bateriaBaixa());
    aguardarCena(m, Item::Baixa);
    TEST_ASSERT_EQUAL_FLOAT(0, m.racao);
    s.carregando = true;
    m.notificar(s);
    TEST_ASSERT_FALSE(m.bateriaBaixa());
    aguardarCena(m, Item::Carregando);
    TEST_ASSERT_EQUAL_FLOAT(1, m.racao);
}

// Liga e desliga sinais ao acaso por uma hora simulada, sem saltos nem espera sem fim.
void teste_rodizio_atende_todos_sem_saltos() {
    Motor m(7);
    Sinais s{};
    s.nivel = 80;
    uint32_t acaso = 11;
    const auto sortear = [&](uint32_t limite) {
        acaso = acaso * 1664525u + 1013904223u;
        return (acaso >> 16) % limite;
    };
    uint32_t espera[Bloqueio::totalItens] = {}, proxima = 100;
    bool visto[Bloqueio::totalItens] = {};
    for (uint32_t i = 0; i < 90000; ++i) {
        if (i == proxima) {
            proxima += 250 + sortear(1000);
            switch (sortear(7)) {
                case 0: s.sd = !s.sd; break;
                case 1: s.operando = !s.operando; break;
                case 2: s.relogio = !s.relogio; break;
                case 3: s.bluetooth = !s.bluetooth; break;
                case 4: s.wifi = !s.wifi; break;
                case 5: s.nivel = s.nivel < 20 ? 80 : 12; break;
                default: s.carregando = !s.carregando;
            }
        }
        m.notificar(s);
        const float x = m.x, prof = m.prof, bola = m.bola.x;
        const float px = m.passaro.x, py = m.passaro.y;
        m.passo();
        TEST_ASSERT_FLOAT_WITHIN(2.3f, x, m.x);
        TEST_ASSERT_FLOAT_WITHIN(0.4f, prof, m.prof);
        TEST_ASSERT_FLOAT_WITHIN(4.7f, bola, m.bola.x);
        TEST_ASSERT_FLOAT_WITHIN(1.8f, px, m.passaro.x);
        TEST_ASSERT_FLOAT_WITHIN(1.8f, py, m.passaro.y);
        for (unsigned n = 0; n < Bloqueio::totalItens; ++n) {
            const bool emCena = m.cena() == Item(n) && m.emCiclo();
            visto[n] |= emCena;
            espera[n] = emCena || !m.notificacoes().ativa(Item(n)) ? 0 : espera[n] + 1;
            TEST_ASSERT_LESS_THAN_UINT32(5000, espera[n]);
        }
    }
    for (const bool ok : visto) TEST_ASSERT_TRUE(ok);
}

void teste_trechos_reconstroem_cena() {
    static Bloqueio::Cena atual{}, exibida{};
    Motor m;
    Sinais s{};
    s.sd = s.relogio = s.bluetooth = s.wifi = true;
    s.nivel = 12;
    unsigned cores = 0;
    for (int i = 0; i < 4000; ++i) {
        s.operando = i / 500 % 2;
        s.carregando = i >= 2000;
        m.notificar(s);
        m.passo();
        atual.desenhar(m);
        for (int y = Bloqueio::Cena::topo; y < Bloqueio::Cena::altura; ++y) {
            const auto trecho = atual.alteracao(y, exibida);
            TEST_ASSERT_TRUE(0 <= trecho.inicio && trecho.inicio <= trecho.fim);
            TEST_ASSERT_TRUE(trecho.fim <= Bloqueio::Cena::largura);
            for (int x = trecho.inicio; x < trecho.fim; ++x) {
                TEST_ASSERT_TRUE(atual.em(x, y) < Bloqueio::totalCores);
                cores |= 1u << atual.em(x, y);
                exibida.ponto(x, y, atual.em(x, y));
            }
            TEST_ASSERT_EQUAL_MEMORY(atual.mapa[y], exibida.mapa[y], sizeof atual.mapa[y]);
            const auto igual = atual.alteracao(y, exibida);
            TEST_ASSERT_EQUAL_INT(igual.inicio, igual.fim);
        }
    }
    TEST_ASSERT_EQUAL_UINT(31, cores);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(teste_trechos_reconstroem_cena);
    RUN_TEST(teste_bateria_baixa_tem_histerese);
    RUN_TEST(teste_indicio_de_carga_preserva_aviso_de_bateria_baixa);
    RUN_TEST(teste_pilha_prioriza_nova_e_bateria_baixa);
    RUN_TEST(teste_pilha_troca_no_fim_do_tempo_ou_com_nova);
    RUN_TEST(teste_cenas_seguem_os_sinais);
    RUN_TEST(teste_rodizio_atende_todos_sem_saltos);
    RUN_TEST(teste_bloqueio_inicial);
    RUN_TEST(teste_aviso_preserva_bloqueio);
    RUN_TEST(teste_animacao_pausa_com_tela_apagada);
    RUN_TEST(teste_disfarce_bloqueia_teclas_ate_soltar);
    RUN_TEST(teste_animacao_continua_com_estouro_do_relogio);
    RUN_TEST(teste_banner_inverte_uma_vez_por_130_ms);
    RUN_TEST(teste_corrida_dura_duas_voltas);
    RUN_TEST(teste_atualizacao_atrasada_nao_reinicia_abertura);
    return UNITY_END();
}
