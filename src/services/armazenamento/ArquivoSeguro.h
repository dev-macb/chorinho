#pragma once
#include <string>

namespace ArquivoSeguro {
    // Invalido indica que o caminho não é um arquivo.
    enum class Leitura { Ausente, Lido, Grande, Invalido, Erro };
    // Em Grande, o texto traz um byte além do limite. Em falhas, fica vazio.
    Leitura lerArquivo(const std::string& caminho, size_t limite, std::string& texto);
    // A base inclui o diretório e o nome do arquivo, sem extensão. Só Lido devolve conteúdo.
    Leitura ler(const std::string& base, size_t limite, std::string& texto);
    bool gravar(const std::string& base, const std::string& texto, bool (*presente)());
    enum class Substituicao { Salvo, Cartao, Conflito, Falha, Recuperar };
    // Atualiza um arquivo existente. O volume deve estar reservado pelo chamador.
    Substituicao substituir(const std::string& caminho, const std::string& original,
                           const std::string& texto, bool (*presente)());
    enum class Exclusao { Apagado, Ausente, Erro };
    Exclusao apagar(const std::string& base);
}
