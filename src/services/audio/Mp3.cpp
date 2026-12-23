#include <core/audio/Mp3.h>
#include <new>

// dr_libs dfbebc36e7a17a0f9511798c1bd77d96f0e74413, licença no cabeçalho.
#define DR_MP3_ONLY_MP3
#define DR_MP3_NO_STDIO
#define DR_MP3_NO_SIMD
#define DRMP3_DATA_CHUNK_SIZE 20480
#define DR_MP3_IMPLEMENTATION
#include <third_party/dr_mp3.h>

namespace Mp3 {
    static drmp3* decoder;

    static size_t leitura(void* arquivo, void* destino, size_t n) {
        return fread(destino, 1, n, static_cast<FILE*>(arquivo));
    }

    static drmp3_bool32 posicionar(void* arquivo, int deslocamento, drmp3_seek_origin base) {
        const int origem = base == DRMP3_SEEK_SET ? SEEK_SET : base == DRMP3_SEEK_CUR ? SEEK_CUR : SEEK_END;
        return fseek(static_cast<FILE*>(arquivo), deslocamento, origem) == 0;
    }

    static drmp3_bool32 posicao(void* arquivo, drmp3_int64* cursor) {
        *cursor = ftell(static_cast<FILE*>(arquivo));
        return *cursor >= 0;
    }

    void fechar() {
        if (!decoder) return;
        drmp3_uninit(decoder);
        delete decoder;
        decoder = nullptr;
    }

    bool abrir(FILE* arquivo, unsigned& hz, unsigned& canais, uint64_t& total) {
        fechar();
        auto* d = new (std::nothrow) drmp3;
        if (!d || !drmp3_init(d, leitura, posicionar, posicao, nullptr, arquivo, nullptr)) {
            delete d;
            return false;
        }
        decoder = d;
        hz = d->sampleRate;
        canais = d->channels;
        const uint64_t corte = uint64_t(d->delayInPCMFrames) + d->paddingInPCMFrames;
        total = d->totalPCMFrameCount != DRMP3_UINT64_MAX && d->totalPCMFrameCount > corte
            ? d->totalPCMFrameCount - corte : 0;
        return true;
    }

    unsigned ler(int16_t* destino, unsigned quadros) {
        return drmp3_read_pcm_frames_s16(decoder, quadros, destino);
    }

    // Sem índice de duração, desconta o cabeçalho e os bytes ainda em fila.
    unsigned progresso() {
        if (!decoder) return 0;
        const auto inicio = decoder->streamStartOffset;
        const auto fim = decoder->streamLength;
        const auto pos = decoder->streamCursor;
        if (fim <= inicio || pos <= inicio + decoder->dataSize) return 0;
        const auto consumido = pos - inicio - decoder->dataSize;
        return consumido >= fim - inicio ? 100 : consumido * 100 / (fim - inicio);
    }
}
