#pragma once
#include <core/interface/QuebraTexto.h>
#include <cstring>

namespace TesteQuebraTexto {
    inline void quebra_por_palavra_ou_caractere() {
        char linha[32];
        const auto cabe = [](const char* texto) { return strlen(texto) <= 8; };
        const char* resto = Menu::quebrarLinha("role seis dados", linha, cabe, true);
        TEST_ASSERT_EQUAL_STRING("role", linha);
        resto = Menu::quebrarLinha(resto, linha, cabe, true);
        TEST_ASSERT_EQUAL_STRING("seis", linha);
        resto = Menu::quebrarLinha(resto, linha, cabe, true);
        TEST_ASSERT_EQUAL_STRING("dados", linha);
        TEST_ASSERT_EQUAL_STRING("", resto);

        resto = Menu::quebrarLinha("role seis", linha, cabe, false);
        TEST_ASSERT_EQUAL_STRING("role sei", linha);
        TEST_ASSERT_EQUAL_STRING("s", resto);
        // Uma palavra maior que a linha é dividida.
        resto = Menu::quebrarLinha("abcdefghij", linha, cabe, true);
        TEST_ASSERT_EQUAL_STRING("abcdefgh", linha);
        TEST_ASSERT_EQUAL_STRING("ij", resto);
    }

    inline void quebra_respeita_utf8_e_linhas() {
        char linha[32], curta[6];
        const auto tres = [](const char* texto) { return strlen(texto) <= 3; };
        const auto sempre = [](const char*) { return true; };
        const auto nunca = [](const char*) { return false; };
        const char* resto = Menu::quebrarLinha("ação", linha, tres, false);
        TEST_ASSERT_EQUAL_STRING("aç", linha);
        TEST_ASSERT_EQUAL_STRING("ão", resto);
        resto = Menu::quebrarLinha("um\ndois", linha, sempre, false);
        TEST_ASSERT_EQUAL_STRING("um", linha);
        TEST_ASSERT_EQUAL_STRING("dois", resto);
        // Sempre avança ao menos um caractere e nunca passa do destino.
        resto = Menu::quebrarLinha("éa", linha, nunca, true);
        TEST_ASSERT_EQUAL_STRING("é", linha);
        TEST_ASSERT_EQUAL_STRING("a", resto);
        resto = Menu::quebrarLinha("abcdéf", curta, sempre, false);
        TEST_ASSERT_EQUAL_STRING("abcd", curta);
        TEST_ASSERT_EQUAL_STRING("éf", resto);
    }
}
