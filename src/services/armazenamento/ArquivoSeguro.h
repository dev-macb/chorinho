#pragma once
#include <string>

namespace ArquivoSeguro {
    // A base inclui o diretório e o nome do arquivo, sem extensão.
    enum class Leitura { Ausente, Lido, Grande, Erro };
    Leitura ler(const std::string& base, size_t limite, std::string& texto);
    bool gravar(const std::string& base, const std::string& texto, bool (*presente)());
    enum class Exclusao { Apagado, Ausente, Erro };
    Exclusao apagar(const std::string& base);
}
