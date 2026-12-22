#pragma once

#ifdef CHORINHO_MEDIR_UI
namespace MetricasUI {
    struct Medicao {
        explicit Medicao(bool completa);
        ~Medicao();
        Medicao(const Medicao&) = delete;
        Medicao& operator=(const Medicao&) = delete;
    };

    void identificar(const char* nome);
    void atualizar();
}
#define UI_COMPLETA() MetricasUI::Medicao medicaoUI(true)
#define UI_PARCIAL() MetricasUI::Medicao medicaoUI(false)
#define UI_TELA(nome) MetricasUI::identificar(nome)
#else
#define UI_COMPLETA() ((void)0)
#define UI_PARCIAL() ((void)0)
#define UI_TELA(nome) ((void)0)
#endif
