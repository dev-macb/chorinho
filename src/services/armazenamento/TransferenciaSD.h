#pragma once
#include <core/armazenamento/TransferenciaSD.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <cerrno>
#include <cstdio>
#include <memory>
#include <new>

namespace Cartao {
    // Executado exclusivamente pela tarefa do SD. Não há outro escritor durante a operação.
    inline Transferencia::Resultado transferir(Transferencia& t, const char* destino,
                                              uint64_t livre, void (*aguardar)(Transferencia&)) {
        using T = Transferencia;
        struct stat info{};
        if (t.cancelou()) return T::Cancelada;
        if (stat(t.origem, &info) || !S_ISREG(info.st_mode)) return T::SemOrigem;
        const uint64_t total = uint32_t(info.st_size);
        if (!stat(destino, &info)) return T::Conflito;
        if (errno != ENOENT) return T::Falha;
        if (t.mover) {
            // No mesmo volume FAT, rename preserva os dados sem copiá-los.
            aguardar(t);
            if (!t.avancar(T::finalizando)) return T::Cancelada;
            if (!rename(t.origem, destino)) return T::Sucesso;
            return errno == EEXIST ? T::Conflito : T::Falha;
        }
        if (total > livre) return T::SemEspaco;
        constexpr size_t bloco = 8192;
        std::unique_ptr<uint8_t[]> buffer(new(std::nothrow) uint8_t[bloco]);
        if (!buffer) return T::Falha;
#ifdef O_BINARY
        constexpr int binario = O_BINARY;
#else
        constexpr int binario = 0;
#endif
        const int entrada = open(t.origem, O_RDONLY | binario);
        if (entrada < 0) return T::Falha;
        const int saida = open(destino, O_CREAT | O_EXCL | O_WRONLY | binario, 0666);
        if (saida < 0) {
            const int erro = errno;
            close(entrada);
            return erro == EEXIST ? T::Conflito : erro == ENOSPC ? T::SemEspaco : T::Falha;
        }
        uint64_t feitos = 0;
        auto resultado = T::Sucesso;
        while (feitos < total && !t.cancelou()) {
            const auto n = read(entrada, buffer.get(), bloco);
            if (n <= 0 || feitos + n > total) { resultado = T::Falha; break; }
            if (t.cancelou()) break;
            const auto gravados = write(saida, buffer.get(), n);
            if (gravados != n) {
                resultado = gravados >= 0 || errno == ENOSPC ? T::SemEspaco : T::Falha;
                break;
            }
            feitos += n;
            if (!t.avancar(int(feitos * 99 / total))) break;
        }
        if (close(entrada)) resultado = T::Falha;
        if (close(saida)) resultado = T::Falha;
        if (!t.avancar(T::finalizando)) resultado = T::Cancelada;
        if (resultado == T::Sucesso && (stat(destino, &info) || uint32_t(info.st_size) != total))
            resultado = T::Falha;
        // Só removemos o arquivo que acabamos de criar com exclusividade.
        if (resultado != T::Sucesso && unlink(destino)) return T::Parcial;
        return resultado;
    }
}
