#include "ArquivoSeguro.h"
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstdint>

namespace ArquivoSeguro {
    enum class Tipo { Ausente, Regular, Erro };

    static Tipo tipo(const char* caminho) {
        struct stat st;
        if (stat(caminho, &st) != 0) return errno == ENOENT ? Tipo::Ausente : Tipo::Erro;
        return S_ISREG(st.st_mode) ? Tipo::Regular : Tipo::Erro;
    }

    Leitura lerArquivo(const std::string& caminho, size_t limite, std::string& texto) {
        texto.clear();
        struct stat st;
        if (stat(caminho.c_str(), &st) != 0) return errno == ENOENT ? Leitura::Ausente : Leitura::Erro;
        if (!S_ISREG(st.st_mode)) return Leitura::Invalido;
        FILE* f = fopen(caminho.c_str(), "rb");
        if (!f) return Leitura::Erro;
        texto.resize(limite + 1);
        const size_t lidos = fread(&texto[0], 1, texto.size(), f);
        const bool leu = !ferror(f);
        const bool fechou = fclose(f) == 0;
        texto.resize(leu && fechou ? lidos : 0);
        if (!leu || !fechou) return Leitura::Erro;
        return lidos > limite ? Leitura::Grande : Leitura::Lido;
    }

    Leitura ler(const std::string& base, size_t limite, std::string& texto) {
        auto resultado = lerArquivo(base + ".json", limite, texto);
        if (resultado == Leitura::Ausente) resultado = lerArquivo(base + ".bak", limite, texto);
        if (resultado != Leitura::Lido) texto.clear();
        return resultado;
    }

    static bool conferir(const char* caminho, const std::string& texto) {
        FILE* f = fopen(caminho, "rb");
        if (!f) return false;
        bool igual = true;
        char buffer[256];
        for (size_t i = 0; igual && i < texto.size(); ) {
            const size_t n = texto.size() - i < sizeof buffer ? texto.size() - i : sizeof buffer;
            igual = fread(buffer, 1, n, f) == n && memcmp(buffer, texto.data() + i, n) == 0;
            i += n;
        }
        igual = igual && fgetc(f) == EOF && !ferror(f);
        return fclose(f) == 0 && igual;
    }

    bool gravar(const std::string& base, const std::string& texto, bool (*presente)()) {
        const auto atual = base + ".json", anterior = base + ".bak", temporario = base + ".tmp";
        const auto tAtual = tipo(atual.c_str()), tAnterior = tipo(anterior.c_str()), tTmp = tipo(temporario.c_str());
        if (tAtual == Tipo::Erro || tAnterior == Tipo::Erro || tTmp == Tipo::Erro) return false;
        if (tTmp == Tipo::Regular && remove(temporario.c_str()) != 0) return false;

        FILE* f = fopen(temporario.c_str(), "wb");
        if (!f) return false;
        const bool escreveu = fwrite(texto.data(), 1, texto.size(), f) == texto.size();
        const bool fechou = fclose(f) == 0;
        if (!escreveu || !fechou || !conferir(temporario.c_str(), texto) || !presente()) return false;

        // Se o atual sumiu numa troca anterior, preserve o .bak até publicar o novo arquivo.
        if (tAtual == Tipo::Regular) {
            if (tAnterior == Tipo::Regular && remove(anterior.c_str()) != 0) return false;
            if (rename(atual.c_str(), anterior.c_str()) != 0) return false;
        }
        if (rename(temporario.c_str(), atual.c_str()) != 0) return false;
        if (tAtual == Tipo::Regular || tAnterior == Tipo::Regular)
            if (remove(anterior.c_str()) != 0) return false;
        return presente();
    }

    static std::string baseEdicao(const std::string& caminho) {
        const size_t inicio = caminho.find_last_of('/') + 1;
        constexpr char sufixo[] = ".chorinho";
        // Reserve espaço para a extensão auxiliar e o número da tentativa.
        if (caminho.size() - inicio + sizeof sufixo + 6 <= 255) return caminho + sufixo;
        uint64_t hash = 14695981039346656037ULL;
        for (size_t i = inicio; i < caminho.size(); ++i) {
            const auto c = static_cast<unsigned char>(caminho[i]);
            hash = (hash ^ (c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c)) * 1099511628211ULL;
        }
        char nome[40];
        snprintf(nome, sizeof nome, "chorinho-edicao-%016llx", static_cast<unsigned long long>(hash));
        return caminho.substr(0, inicio) + nome;
    }

    Substituicao substituir(const std::string& caminho, const std::string& original,
                           const std::string& texto, bool (*presente)()) {
        using R = Substituicao;
        if (!presente()) return R::Cartao;
        const auto base = baseEdicao(caminho), copia = base + ".bak";
        const auto atual = tipo(caminho.c_str()), anterior = tipo(copia.c_str());
        if (atual == Tipo::Erro || anterior == Tipo::Erro) return R::Conflito;
        if (anterior == Tipo::Regular) {
            // Uma tentativa interrompida pode ter deixado apenas o original na cópia.
            if (atual != Tipo::Ausente || !conferir(copia.c_str(), original)) return R::Conflito;
            if (!presente() || rename(copia.c_str(), caminho.c_str()) != 0) return R::Recuperar;
        } else if (atual != Tipo::Regular || !conferir(caminho.c_str(), original)) {
            return R::Conflito;
        }

#ifdef O_BINARY
        constexpr int binario = O_BINARY;
#else
        constexpr int binario = 0;
#endif
        std::string temporario;
        int fd = -1;
        for (unsigned tentativa = 0; tentativa < 32; ++tentativa) {
            temporario = base + "." + std::to_string(tentativa) + ".tmp";
            fd = open(temporario.c_str(), O_CREAT | O_EXCL | O_WRONLY | binario, 0666);
            if (fd >= 0) break;
            if (errno != EEXIST) return R::Falha;
        }
        if (fd < 0) return R::Conflito;

        const auto gravados = write(fd, texto.data(), texto.size());
        const bool fechou = close(fd) == 0;
        const auto limparTemporario = [&] { if (presente()) remove(temporario.c_str()); };
        if (gravados < 0 || size_t(gravados) != texto.size() || !fechou ||
            !conferir(temporario.c_str(), texto)) {
            limparTemporario();
            return R::Falha;
        }

        if (!presente()) return R::Cartao;
        if (rename(caminho.c_str(), copia.c_str()) != 0) {
            limparTemporario();
            return R::Falha;
        }
        if (!presente()) return R::Recuperar;
        if (rename(temporario.c_str(), caminho.c_str()) != 0) {
            if (!presente() || tipo(caminho.c_str()) != Tipo::Ausente ||
                rename(copia.c_str(), caminho.c_str()) != 0) return R::Recuperar;
            limparTemporario();
            return R::Falha;
        }

        // A gravação já foi publicada. Se a limpeza falhar, a cópia anterior fica no cartão.
        if (presente()) remove(copia.c_str());
        return R::Salvo;
    }

    Exclusao apagar(const std::string& base) {
        bool apagou = false;
        // O .json sai por último: sem ele, um .bak esquecido voltaria a valer na leitura.
        for (const char* extensao : {".tmp", ".bak", ".json"}) {
            const auto caminho = base + extensao;
            const auto encontrado = tipo(caminho.c_str());
            if (encontrado == Tipo::Ausente) continue;
            if (encontrado == Tipo::Erro || remove(caminho.c_str()) != 0) return Exclusao::Erro;
            apagou = true;
        }
        return apagou ? Exclusao::Apagado : Exclusao::Ausente;
    }
}
