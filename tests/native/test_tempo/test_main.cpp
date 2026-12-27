#include <unity.h>
#include <initializer_list>
#include <core/energia/Inatividade.h>
#include <core/interface/MenuPrincipal.h>
#include <core/bloqueio/Disfarce.h>
#include <core/relogio/PainelRelogio.h>
#include <core/relogio/Relogio.h>

using namespace Tempo;
using Menu::Acao;
using P = Pagina;

void setUp() {}
void tearDown() {}

void teste_menu_e_retorno() {
    Menu::Estado menu;
    menu.aplicar(Acao::Numero3);
    TEST_ASSERT_TRUE(menu.relogioSelecionado());
    Motor m;
    Painel p;
    p.abrir();
    TEST_ASSERT_EQUAL_INT(1,p.linha);
    p.aplicar(Acao::Cima,m,0);
    p.aplicar(Acao::Cima,m,0);
    p.aplicar(Acao::Confirmar,m,0);
    TEST_ASSERT_TRUE(p.pagina == P::Pomodoro);
    p.aplicar(Acao::Confirmar,m,100);
    p.aplicar(Acao::Voltar,m,200);
    TEST_ASSERT_TRUE(p.pagina == P::Lista);
    TEST_ASSERT_EQUAL_INT(4,p.linha);
    p.aplicar(Acao::Voltar,m,400);
    TEST_ASSERT_TRUE(p.pagina == P::Fechado);
    TEST_ASSERT_TRUE(m.pomodoro.rodando);
    TEST_ASSERT_EQUAL_UINT(300,m.pomodoro.decorrido(400));
}

void teste_pausa_e_retomada() {
    Contagem c;
    const uint64_t t = UINT32_MAX - 500;
    c.alternar(t);
    c.alternar(t + 1500);
    TEST_ASSERT_EQUAL_UINT(1500,c.decorrido(t + 5000));
    c.alternar(t + 5200);
    TEST_ASSERT_EQUAL_UINT(2300,c.decorrido(t + 6000));
    c.zerar();
    TEST_ASSERT_FALSE(c.rodando);
    TEST_ASSERT_EQUAL_UINT(0,c.decorrido(t + 8000));
}

void teste_temporizador() {
    Motor m;
    Painel p;
    p.pagina = P::Timer;
    m.duracao = 0;
    p.aplicar(Acao::Confirmar,m,0);
    TEST_ASSERT_FALSE(m.timer.rodando);
    p.aplicar(Acao::Esquerda,m,0);
    p.aplicar(Acao::Baixo,m,0);
    TEST_ASSERT_EQUAL_UINT(59,m.duracao);
    p.aplicar(Acao::Cima,m,0);
    p.aplicar(Acao::Cima,m,0);
    p.aplicar(Acao::Confirmar,m,500);
    TEST_ASSERT_TRUE(p.aplicar(Acao::ReiniciarCiclo,m,600) == Pedido::Nenhum);
    m.atualizar(1499);
    TEST_ASSERT_TRUE(m.aviso() == Nenhum);
    m.atualizar(1500);
    TEST_ASSERT_TRUE(m.aviso() == FimTimer);
    TEST_ASSERT_FALSE(m.timer.rodando);
    m.dispensar(FimTimer,true,1500);
    m.atualizar(500000);
    TEST_ASSERT_TRUE(m.aviso() == Nenhum);
}

void teste_dias_soneca_e_fila() {
    Motor m;
    tm data = {};
    data.tm_year = 126;
    data.tm_mday = 4;
    data.tm_hour = 7;
    for (unsigned i = 0; i < 2; ++i) {
        m.config.alarmes[i].ativo = 1;
        m.config.alarmes[i].dias = 2;
    }
    m.verificarHora(data);
    TEST_ASSERT_TRUE(m.aviso() == Nenhum);
    data.tm_wday = 1;
    data.tm_yday = 4;
    m.verificarHora(data);
    TEST_ASSERT_TRUE(m.aviso() == Alarme1);
    m.dispensar(Alarme1,true,1000);
    TEST_ASSERT_TRUE(m.aviso() == Alarme2);
    m.dispensar(Alarme2,false,2000);
    m.verificarHora(data);
    m.atualizar(300999);
    TEST_ASSERT_TRUE(m.aviso() == Nenhum);
    m.atualizar(301000);
    TEST_ASSERT_TRUE(m.aviso() == Alarme1);
    m.dispensar(Alarme1,false,301001);
    data.tm_yday += 7;
    m.verificarHora(data);
    TEST_ASSERT_TRUE(m.aviso() == Alarme1);
}

void teste_pomodoro_termina_sem_intervalo() {
    Motor m;
    m.pomodoro.alternar(0);
    m.atualizar(20*minuto - 1);
    TEST_ASSERT_TRUE(m.pomodoro.rodando);
    m.atualizar(20*minuto);
    TEST_ASSERT_TRUE(m.aviso() == FimFoco);
    TEST_ASSERT_FALSE(m.pomodoro.rodando);
    m.dispensar(FimFoco,false,20*minuto);
    m.atualizar(120*minuto);
    TEST_ASSERT_TRUE(m.aviso() == Nenhum);
    TEST_ASSERT_EQUAL_UINT(0,m.pomodoro.decorrido(120*minuto));
    m.config.foco = 1;
    m.pomodoro.alternar(120*minuto);
    m.atualizar(121*minuto);
    TEST_ASSERT_TRUE(m.aviso() == FimFoco);
}

static void disparar(Motor& m) {
    tm hora = {};
    hora.tm_year = 126;
    hora.tm_mday = 1;
    hora.tm_hour = 7;
    m.config.alarmes[0].ativo = 1;
    m.verificarHora(hora);
    TEST_ASSERT_TRUE(m.aviso() == Alarme1);
}

void teste_despertar_com_tela_apagada() {
    using E = Energia::Inatividade::Evento;
    Energia::Inatividade tela;
    tela.carregar(15);
    tela.atualizar(0,true);
    TEST_ASSERT_TRUE(tela.atualizar(15000,false) == E::Apagar);
    Motor m;
    disparar(m);
    Bloqueio::Controle b;
    TEST_ASSERT_TRUE(b.atualizar(20000,false,false,m.aviso()!=Nenhum) == Bloqueio::Evento::Aviso);
    TEST_ASSERT_TRUE(tela.atualizar(20000,true) == E::Acordar);
    m.dispensar(Alarme1,false,21000);
    TEST_ASSERT_TRUE(b.atualizar(21000,false,false,m.aviso()!=Nenhum) == Bloqueio::Evento::Menu);
    TEST_ASSERT_TRUE(tela.atualizar(21000,false) == E::Normal);
    TEST_ASSERT_TRUE(tela.atualizar(35000,false) == E::Apagar);
}

void teste_alarme_soneca_mantem_bloqueio() {
    using E = Bloqueio::Evento;
    Bloqueio::Controle b;
    Motor m;
    TEST_ASSERT_TRUE(b.atualizar(0,true,false) == E::Entrar);
    TEST_ASSERT_TRUE(b.atualizar(4500,false,false) == E::Animar);
    disparar(m);
    TEST_ASSERT_TRUE(b.atualizar(5000,true,false,m.aviso()!=Nenhum) == E::Aviso);
    TEST_ASSERT_TRUE(b.bloqueado());
    TEST_ASSERT_EQUAL_UINT(4500,b.instante());
    m.dispensar(Alarme1,true,5000);
    TEST_ASSERT_TRUE(b.atualizar(5100,false,true,m.aviso()!=Nenhum) == E::Animar);
    m.atualizar(305000);
    TEST_ASSERT_TRUE(b.atualizar(305000,false,false,m.aviso()!=Nenhum) == E::Aviso);
    m.dispensar(Alarme1,false,305000);
    TEST_ASSERT_TRUE(b.atualizar(305100,false,false,m.aviso()!=Nenhum) == E::Animar);
    TEST_ASSERT_TRUE(b.atualizar(305200,true,false) == E::Sair);
}

void teste_configuracao_e_cancelamento() {
    Motor m;
    Painel p;
    p.pagina = P::Alarmes;
    p.aplicar(Acao::Baixo,m,0);
    p.aplicar(Acao::Confirmar,m,0);
    p.aplicar(Acao::Cima,m,0);
    TEST_ASSERT_EQUAL_UINT(1,p.rascunho.alarmes[0].ativo);
    p.aplicar(Acao::Esquerda,m,0);
    p.aplicar(Acao::Baixo,m,0);
    TEST_ASSERT_EQUAL_UINT(126,p.rascunho.alarmes[0].dias);
    TEST_ASSERT_TRUE(p.aplicar(Acao::Confirmar,m,0) == Pedido::SalvarAlarme);
    p.rascunho.alarmes[0].dias = 0;
    TEST_ASSERT_FALSE(p.rascunho.validas());
    TEST_ASSERT_TRUE(p.aplicar(Acao::Confirmar,m,0) == Pedido::Desenhar);
    TEST_ASSERT_NOT_NULL(p.erro);
    p.aplicar(Acao::Voltar,m,0);
    TEST_ASSERT_EQUAL_UINT(0,m.config.alarmes[0].ativo);
    p.pagina = P::Pomodoro;
    p.aplicar(Acao::Configurar,m,0);
    p.aplicar(Acao::Cima,m,0);
    TEST_ASSERT_EQUAL_UINT(21,p.rascunho.foco);
    TEST_ASSERT_TRUE(p.aplicar(Acao::Confirmar,m,0) == Pedido::SalvarCiclo);
    p.rascunho.foco = 0;
    TEST_ASSERT_FALSE(p.rascunho.validas());
    TEST_ASSERT_EQUAL_UINT(20,m.config.foco);
}

void teste_zerar_e_reiniciar() {
    Motor m;
    Painel p;
    p.pagina = P::Cronometro;
    p.aplicar(Acao::Confirmar,m,0);
    p.aplicar(Acao::Zerar,m,100);
    TEST_ASSERT_FALSE(m.cronometro.rodando);
    TEST_ASSERT_EQUAL_UINT(0,m.cronometro.decorrido(500));
    p.pagina = P::Timer;
    p.aplicar(Acao::Confirmar,m,1000);
    p.aplicar(Acao::Zerar,m,2000);
    TEST_ASSERT_FALSE(m.timer.rodando);
    TEST_ASSERT_EQUAL_UINT(0,m.duracao);
    m.atualizar(10*minuto);
    TEST_ASSERT_TRUE(m.aviso() == Nenhum);
    p.aplicar(Acao::Cima,m,10*minuto);
    TEST_ASSERT_EQUAL_UINT(60,m.duracao);
    p.pagina = P::Pomodoro;
    p.aplicar(Acao::Confirmar,m,10*minuto);
    m.atualizar(29*minuto);
    TEST_ASSERT_TRUE(m.pomodoro.rodando);
    TEST_ASSERT_TRUE(p.aplicar(Acao::Zerar,m,29*minuto) == Pedido::Nenhum);
    p.aplicar(Acao::ReiniciarCiclo,m,29*minuto);
    TEST_ASSERT_FALSE(m.pomodoro.rodando);
    m.atualizar(51*minuto);
    TEST_ASSERT_TRUE(m.aviso() == Nenhum);
    TEST_ASSERT_EQUAL_UINT(0,m.pomodoro.decorrido(51*minuto));
    TEST_ASSERT_EQUAL_UINT(20,m.config.foco);
    p.aplicar(Acao::Confirmar,m,52*minuto);
    TEST_ASSERT_TRUE(m.pomodoro.rodando);
    p.aplicar(Acao::Confirmar,m,53*minuto);
    TEST_ASSERT_FALSE(m.pomodoro.rodando);
    p.aplicar(Acao::ReiniciarCiclo,m,54*minuto);
    TEST_ASSERT_FALSE(m.pomodoro.rodando);
    TEST_ASSERT_EQUAL_UINT(0,m.pomodoro.acumulado);
}

void teste_tres_alarmes_e_migracao() {
    PreferenciasV1 antiga;
    antiga.foco = 25;
    antiga.alarmes[2].hora = 19;
    antiga.alarmes[3].ativo = 1;
    Motor m;
    m.config = antiga.migrar();
    TEST_ASSERT_EQUAL_UINT(3,quantidade);
    TEST_ASSERT_EQUAL_UINT(19,m.config.alarmes[2].hora);
    TEST_ASSERT_EQUAL_UINT(20,m.config.foco);
    antiga.foco = 40;
    TEST_ASSERT_EQUAL_UINT(40,antiga.migrar().foco);
    Painel p;
    p.abrir();
    p.aplicar(Acao::Confirmar,m,0);
    TEST_ASSERT_EQUAL_INT(1,p.alarme);
    p.aplicar(Acao::Cima,m,0);
    p.aplicar(Acao::Cima,m,0);
    TEST_ASSERT_EQUAL_INT(3,p.alarme);
    p.aplicar(Acao::Baixo,m,0);
    TEST_ASSERT_EQUAL_INT(0,p.alarme);
}

void teste_data_invalida_nao_bloqueia_contagens() {
    tm data = {};
    TEST_ASSERT_FALSE(Relogio::valida(data));
    data.tm_year = 124;
    data.tm_mon = 1;
    data.tm_mday = 29;
    TEST_ASSERT_TRUE(Relogio::valida(data));
    data.tm_hour = 24;
    TEST_ASSERT_FALSE(Relogio::valida(data));
    data.tm_hour = 7;
    data.tm_year = 125;
    TEST_ASSERT_FALSE(Relogio::valida(data));
    TEST_ASSERT_TRUE(Relogio::Edicao(data).instante() == time_t(-1));
    Motor m;
    m.config.alarmes[0].ativo = 1;
    m.cronometro.alternar(0);
    m.timer.alternar(0);
    m.pomodoro.alternar(0);
    m.verificarHora(data);
    TEST_ASSERT_TRUE(m.aviso() == Nenhum);
    m.atualizar(5*minuto);
    TEST_ASSERT_TRUE(m.aviso() == FimTimer);
    TEST_ASSERT_TRUE(m.cronometro.rodando && m.pomodoro.rodando);
}

void teste_indicador_relogio() {
    Motor m;
    TEST_ASSERT_FALSE(m.temFuncaoAtiva(true));
    for (auto* c : {&m.cronometro, &m.timer, &m.pomodoro}) {
        c->alternar(0);
        TEST_ASSERT_TRUE(m.temFuncaoAtiva(false));
        c->alternar(1000);
        TEST_ASSERT_FALSE(m.temFuncaoAtiva(true));
    }
    m.config.alarmes[2].ativo = 1;
    TEST_ASSERT_FALSE(m.temFuncaoAtiva(false));
    TEST_ASSERT_TRUE(m.temFuncaoAtiva(true));
    m.timer.alternar(1000);
    m.config.alarmes[2].ativo = 0;
    TEST_ASSERT_TRUE(m.temFuncaoAtiva(true));
    m.atualizar(301000);
    TEST_ASSERT_FALSE(m.temFuncaoAtiva(true));
    m.soneca[0] = 400000;
    TEST_ASSERT_TRUE(m.temFuncaoAtiva(false));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(teste_indicador_relogio);
    RUN_TEST(teste_zerar_e_reiniciar);
    RUN_TEST(teste_tres_alarmes_e_migracao);
    RUN_TEST(teste_data_invalida_nao_bloqueia_contagens);
    RUN_TEST(teste_menu_e_retorno);
    RUN_TEST(teste_pausa_e_retomada);
    RUN_TEST(teste_temporizador);
    RUN_TEST(teste_dias_soneca_e_fila);
    RUN_TEST(teste_pomodoro_termina_sem_intervalo);
    RUN_TEST(teste_despertar_com_tela_apagada);
    RUN_TEST(teste_alarme_soneca_mantem_bloqueio);
    RUN_TEST(teste_configuracao_e_cancelamento);
    return UNITY_END();
}
