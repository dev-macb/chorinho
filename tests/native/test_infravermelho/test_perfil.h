#pragma once
#include <core/conectividade/PerfilIR.h>
#include <fstream>
#include <iterator>

namespace TestePerfilIR {
    using namespace Infravermelho;

    inline bool ler(Aparelho aparelho, const std::string& texto, Perfil& perfil, size_t bloco = 7) {
        LeitorPerfil leitor(aparelho, perfil);
        for (size_t i = 0; i < texto.size(); i += bloco)
            leitor.receber(texto.data() + i, std::min(bloco, texto.size() - i));
        return leitor.concluir();
    }

    inline std::string comando(const char* nome, const char* protocolo, const char* endereco, const char* codigo) {
        return std::string("#\nname: ") + nome + "\ntype: parsed\nprotocol: " + protocolo +
               "\naddress: " + endereco + "\ncommand: " + codigo + "\n";
    }

    inline std::string bruto(const std::string& nome, const std::string& dados) {
        return "#\nname: " + nome + "\ntype: raw\nfrequency: 36000\nduty_cycle: 0.330000\ndata: " + dados + "\n";
    }

    constexpr char inicio[] = "Filetype: IR signals file\nVersion: 1\n";
    constexpr uint16_t marca = Onda::marca;

    inline void exemplos_do_cartao_sao_transmissiveis() {
        const struct { Aparelho aparelho; const char* arquivo; unsigned minimo; } exemplos[] = {
            {Aparelho::Tv, "tv/Hisense 32A4HAU.ir", 6}, {Aparelho::Tv, "tv/Samsung QN43Q60AAF.ir", 5},
            {Aparelho::Som, "som/Bose Solo 5.ir", 4}, {Aparelho::Som, "som/Samsung HW-Q600A.ir", 4},
            {Aparelho::Ar, "ar/Daikin ARC480A41.ir", 2}, {Aparelho::Ar, "ar/Midea MAW05R1WBL.ir", 2}
        };
        for (const auto& exemplo : exemplos) {
            const auto caminho = std::string("exemplos/infravermelho/") + exemplo.arquivo;
            std::ifstream arquivo(caminho, std::ios::binary);
            TEST_ASSERT_TRUE_MESSAGE(arquivo.is_open(), exemplo.arquivo);
            const std::string texto((std::istreambuf_iterator<char>(arquivo)), std::istreambuf_iterator<char>());
            Perfil perfil;
            TEST_ASSERT_TRUE_MESSAGE(ler(exemplo.aparelho, texto, perfil, 512), exemplo.arquivo);
            const auto prontos = std::count_if(perfil.comandos.begin(), perfil.comandos.end(),
                                               [](const Comando& comando) { return comando.onda.pronto(); });
            TEST_ASSERT_TRUE_MESSAGE(prontos >= exemplo.minimo, exemplo.arquivo);
        }
    }

    // Lê os bits pela duração do espaço, a partir do cabeçalho.
    inline uint32_t bitsNec(const Onda& onda) {
        uint32_t valor = 0;
        for (unsigned i = 0; i < 32; ++i) valor |= uint32_t(onda.pulsos[3 + 2 * i] > 1000) << i;
        return valor;
    }

    inline void protocolos() {
        Onda onda;
        TEST_ASSERT_TRUE(codificar("NEC", 0x04, 0x08, onda));
        TEST_ASSERT_EQUAL_UINT(67, onda.pulsos.size());
        TEST_ASSERT_EQUAL_HEX16(marca | 9000, onda.pulsos[0]);
        TEST_ASSERT_EQUAL_HEX16(4500, onda.pulsos[1]);
        TEST_ASSERT_EQUAL_HEX32(0xf708fb04, bitsNec(onda));
        TEST_ASSERT_TRUE(onda.pulsos == criarOnda({Protocolo::Nec, 0x04, 0x08}).pulsos);
        // No NEC estendido dos arquivos, o segundo byte do comando é livre.
        TEST_ASSERT_TRUE(codificar("NECext", 0x7484, 0x00ff, onda));
        TEST_ASSERT_EQUAL_HEX32(0x00ff7484, bitsNec(onda));
        TEST_ASSERT_TRUE(codificar("Samsung32", 0x07, 0x02, onda));
        TEST_ASSERT_EQUAL_HEX16(marca | 4500, onda.pulsos[0]);
        TEST_ASSERT_EQUAL_HEX32(0xfd020707, bitsNec(onda));

        TEST_ASSERT_TRUE(codificar("SIRC", 0x01, 0x15, onda));
        TEST_ASSERT_EQUAL_UINT(40000, onda.frequencia);
        TEST_ASSERT_EQUAL_HEX16(marca | 2400, onda.pulsos[0]);
        TEST_ASSERT_EQUAL_HEX16(marca | 1200, onda.pulsos[2]);
        TEST_ASSERT_EQUAL_HEX16(marca | 600, onda.pulsos[4]);
        uint32_t tempo = 0;
        // Abertura, 12 bits e a pausa até o próximo quadro.
        TEST_ASSERT_EQUAL_UINT(80, onda.pulsos.size());
        for (unsigned i = 0; i < 27; ++i) tempo += onda.pulsos[i] & Onda::duracaoMaxima;
        TEST_ASSERT_EQUAL_UINT(45000, tempo);

        TEST_ASSERT_FALSE(codificar("RC6", 0, 0x0c, onda));
        TEST_ASSERT_FALSE(codificar("NEC", 0x100, 0, onda));
        TEST_ASSERT_FALSE(codificar("SIRC", 0x20, 0, onda));
        TEST_ASSERT_FALSE(codificar("SIRC", 0, 0x80, onda));
        TEST_ASSERT_FALSE(onda.pronto());
    }

    inline void duracao_longa_ocupa_varias_posicoes() {
        Onda onda;
        onda.incluir(true, 500);
        onda.incluir(false, 70000);
        TEST_ASSERT_EQUAL_UINT(4, onda.pulsos.size());
        TEST_ASSERT_EQUAL_HEX16(32767, onda.pulsos[1]);
        TEST_ASSERT_EQUAL_HEX16(32767, onda.pulsos[2]);
        TEST_ASSERT_EQUAL_HEX16(4466, onda.pulsos[3]);
        TEST_ASSERT_EQUAL_UINT(71, onda.duracaoMs());
        for (unsigned i = 0; i < Onda::limite - 4; ++i) onda.incluir(i % 2 == 0, 500);
        TEST_ASSERT_TRUE(onda.pronto());
        onda.incluir(true, 500);
        TEST_ASSERT_FALSE(onda.pronto());
    }

    inline void nomes_dos_botoes() {
        for (const char* nome : {"Power", "POWER", "On_off", "Ligar"})
            TEST_ASSERT_TRUE(identificar(nome) == Funcao::Ligar);
        for (const char* nome : {"Vol+", "VOL_UP", "Volume up", "vol-up"})
            TEST_ASSERT_TRUE(identificar(nome) == Funcao::VolumeMais);
        for (const char* nome : {"Vol-", "Vol_dn", "Vol_Down"})
            TEST_ASSERT_TRUE(identificar(nome) == Funcao::VolumeMenos);
        TEST_ASSERT_TRUE(identificar("CH-") == Funcao::CanalAnterior);
        TEST_ASSERT_TRUE(identificar("Ch_next") == Funcao::CanalSeguinte);
        TEST_ASSERT_TRUE(identificar("Source") == Funcao::Nenhuma);
    }

    inline void perfil_preenche_os_botoes() {
        const auto texto = inicio + comando("Source", "NEC", "04 00 00 00", "0B 00 00 00") +
            comando("Power", "RC6", "00 00 00 00", "0C 00 00 00") +
            comando("Power", "NEC", "04 00 00 00", "08 00 00 00") +
            comando("Power", "NEC", "04 00 00 00", "09 00 00 00") +
            comando("Mute", "RC6", "00 00 00 00", "0D 00 00 00") +
            comando("Ch_next", "NEC", "04 00 00 00", "00 00 00 00");
        Perfil perfil;
        TEST_ASSERT_TRUE(ler(Aparelho::Tv, texto, perfil));
        TEST_ASSERT_EQUAL_UINT(6, perfil.comandos.size());
        // Vale a primeira opção transmissível.
        TEST_ASSERT_EQUAL_HEX32(0xf708fb04, bitsNec(perfil.comandos[0].onda));
        TEST_ASSERT_EQUAL_STRING("Mute", perfil.comandos[1].nome.c_str());
        TEST_ASSERT_FALSE(perfil.comandos[1].onda.pronto());
        TEST_ASSERT_TRUE(perfil.comandos[2].nome.empty());
        TEST_ASSERT_TRUE(perfil.comandos[5].onda.pronto());
        TEST_ASSERT_TRUE(perfil.utilizavel());
        // O som não usa os canais.
        TEST_ASSERT_TRUE(ler(Aparelho::Som, inicio + comando("Ch_next", "NEC", "04", "00"), perfil));
        TEST_ASSERT_EQUAL_UINT(4, perfil.comandos.size());
        TEST_ASSERT_FALSE(perfil.utilizavel());
    }

    inline void perfil_de_ar_guarda_os_sinais_brutos() {
        const std::string dados = "9000 4500 560 1690 560 560 560 40000 9000 4500 560";
        std::string texto = inicio + bruto("16 °C", dados) + bruto("Ruído", "30 40 50");
        // Aceita CRLF e arquivo sem quebra na última linha.
        for (size_t i = 0; (i = texto.find('\n', i)) != std::string::npos; i += 2) texto.insert(i, "\r");
        texto.erase(texto.size() - 2);
        for (const size_t bloco : {size_t(1), size_t(13), texto.size()}) {
            Perfil perfil;
            TEST_ASSERT_TRUE(ler(Aparelho::Ar, texto, perfil, bloco));
            TEST_ASSERT_EQUAL_UINT(2, perfil.comandos.size());
            const auto& onda = perfil.comandos[0].onda;
            TEST_ASSERT_EQUAL_STRING("16 °C", perfil.comandos[0].nome.c_str());
            TEST_ASSERT_EQUAL_UINT(36000, onda.frequencia);
            TEST_ASSERT_EQUAL_UINT(33, onda.ciclo);
            TEST_ASSERT_EQUAL_UINT(12, onda.pulsos.size());
            TEST_ASSERT_EQUAL_HEX16(32767, onda.pulsos[7]);
            TEST_ASSERT_EQUAL_HEX16(7233, onda.pulsos[8]);
            TEST_ASSERT_EQUAL_HEX16(marca | 9000, onda.pulsos[9]);
            TEST_ASSERT_FALSE(perfil.comandos[1].onda.pronto());
        }
    }

    inline void perfil_respeita_os_limites() {
        Perfil perfil;
        TEST_ASSERT_FALSE(ler(Aparelho::Ar, "qualquer texto\nname: Power\n", perfil));
        TEST_ASSERT_FALSE(ler(Aparelho::Ar, "", perfil));

        std::string longo, medio, texto = inicio;
        for (unsigned i = 0; i < 480; ++i) longo += "500 ";
        for (unsigned i = 0; i < 400; ++i) medio += "500 ";
        TEST_ASSERT_TRUE(ler(Aparelho::Ar, inicio + bruto("Longo", longo), perfil));
        TEST_ASSERT_FALSE(perfil.utilizavel());

        for (unsigned i = 0; i < 31; ++i) texto += bruto("Item", medio);
        TEST_ASSERT_TRUE(ler(Aparelho::Ar, texto, perfil));
        TEST_ASSERT_EQUAL_UINT(Perfil::maxPulsos / 400, perfil.comandos.size());
        TEST_ASSERT_TRUE(perfil.cortado);

        texto = inicio;
        for (unsigned i = 0; i < 41; ++i) texto += comando("Item", "NEC", "04", "08");
        TEST_ASSERT_TRUE(ler(Aparelho::Ar, texto, perfil));
        TEST_ASSERT_EQUAL_UINT(40, perfil.comandos.size());
        TEST_ASSERT_TRUE(perfil.cortado);

        // O corte do nome não divide um caractere.
        const std::string nome(43, 'a');
        TEST_ASSERT_TRUE(ler(Aparelho::Ar, inicio + comando((nome + "çb").c_str(), "NEC", "04", "08"), perfil));
        TEST_ASSERT_EQUAL_STRING((nome + "ç").c_str(), perfil.comandos[0].nome.c_str());
    }

    inline void catalogo_filtra_e_ordena() {
        CatalogoPerfis catalogo;
        for (const char* nome : {"samsung.ir", "LG.IR", "leia.txt", "._LG.ir", ".ir", "Gree.ir"}) catalogo.incluir(nome);
        catalogo.ordenar();
        TEST_ASSERT_EQUAL_UINT(3, catalogo.nomes.size());
        TEST_ASSERT_EQUAL_STRING("Gree", catalogo.nomes[0].c_str());
        TEST_ASSERT_EQUAL_UINT(2, catalogo.posicao("samsung"));
        TEST_ASSERT_EQUAL_UINT(0, catalogo.posicao("ausente"));
        for (unsigned i = 0; i < 62; ++i) catalogo.incluir("x.ir");
        TEST_ASSERT_EQUAL_UINT(64, catalogo.nomes.size());
        TEST_ASSERT_TRUE(catalogo.cortado);
    }
}
