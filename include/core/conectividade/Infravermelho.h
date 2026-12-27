#pragma once

#include <core/interface/Confirmacao.h>
#include <core/interface/EntradaTexto.h>
#include <array>
#include <stdint.h>

namespace Infravermelho {
    enum class Protocolo { Nec, NecEstendido };

    inline unsigned digitosEndereco(Protocolo protocolo) {
        return protocolo == Protocolo::Nec ? 2 : 4;
    }

    inline const char* nome(Protocolo protocolo) {
        return protocolo == Protocolo::Nec ? "NEC" : "NEC estendido";
    }

    struct Codigo {
        Protocolo protocolo;
        uint16_t endereco;
        uint8_t comando;

        bool valido() const {
            return (protocolo == Protocolo::Nec && endereco <= 0xff) ||
                   protocolo == Protocolo::NecEstendido;
        }
    };

    inline bool lerHex(const char* texto, unsigned digitos, uint16_t& valor) {
        if (texto[0] == '0' && (texto[1] == 'x' || texto[1] == 'X')) texto += 2;
        if (!*texto) return false;
        uint16_t numero = 0;
        for (; *texto; ++texto) {
            if (!digitos--) return false;
            const char c = *texto;
            unsigned nibble;
            if (c >= '0' && c <= '9') nibble = c - '0';
            else if (c >= 'a' && c <= 'f') nibble = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') nibble = c - 'A' + 10;
            else return false;
            numero = (numero << 4) | nibble;
        }
        valor = numero;
        return true;
    }

    struct Pulso {
        uint16_t marca, espaco;
    };
    using QuadroNec = std::array<Pulso, 34>;

    inline QuadroNec codificarNec(Codigo codigo) {
        const uint8_t baixo = codigo.endereco;
        const uint8_t alto = codigo.protocolo == Protocolo::Nec ? uint8_t(~baixo) : codigo.endereco >> 8;
        const uint8_t bytes[] = {baixo, alto, codigo.comando, uint8_t(~codigo.comando)};
        QuadroNec quadro{};
        quadro[0] = {9000, 4500};
        unsigned i = 1;
        for (uint8_t byte : bytes) {
            for (unsigned bit = 0; bit < 8; ++bit)
                quadro[i++] = {560, uint16_t(byte & (1u << bit) ? 1690 : 560)};
        }
        quadro[i] = {560, 0};
        return quadro;
    }

    enum class Estado { Inativo, Enviando, Enviado, Falha, Cancelado };
    enum class Sinal { Aguardando, Concluido, Erro };
    enum class Falha { Nenhuma, Inicializacao, Hardware, Prazo };

    struct Emissor {
        static constexpr uint32_t timeoutMs = 150;
        bool disponivel = false;
        Estado estado = Estado::Inativo;
        Falha falha = Falha::Nenhuma;

        void configurar(bool ok) {
            disponivel = ok;
            estado = ok ? Estado::Inativo : Estado::Falha;
            falha = ok ? Falha::Nenhuma : Falha::Inicializacao;
        }

        bool pronto() const { return disponivel && estado != Estado::Enviando; }

        bool iniciar(uint32_t agora, bool iniciou, uint32_t limite = timeoutMs) {
            if (!pronto()) return false;
            inicio = agora;
            prazo = limite;
            estado = iniciou ? Estado::Enviando : Estado::Falha;
            falha = iniciou ? Falha::Nenhuma : Falha::Hardware;
            return iniciou;
        }

        // Retorna true quando o adaptador precisa parar a transmissão.
        bool atualizar(uint32_t agora, Sinal sinal) {
            if (estado != Estado::Enviando) return false;
            if (sinal == Sinal::Concluido) {
                estado = Estado::Enviado;
                return false;
            }
            if (sinal == Sinal::Aguardando && agora - inicio < prazo) return false;
            estado = Estado::Falha;
            falha = sinal == Sinal::Erro ? Falha::Hardware : Falha::Prazo;
            return true;
        }

        bool cancelar() {
            if (estado != Estado::Enviando) return false;
            estado = Estado::Cancelado;
            return true;
        }

        void falhaAoParar() {
            disponivel = false;
            estado = Estado::Falha;
            falha = Falha::Hardware;
        }

    private:
        uint32_t inicio = 0, prazo = timeoutMs;
    };

    struct Formulario {
        enum Campo { ProtocoloIR, Endereco, Comando, Total };
        enum class Aviso { Nenhum, HexInvalido, EmissorIndisponivel, Enviando, Limite };
        enum class Efeito { Nenhum, Sair, AbrirConfirmacao, FecharConfirmacao, Transmitir, CancelarEnvio };

        Campo foco = ProtocoloIR;
        Protocolo protocolo = Protocolo::Nec;
        EntradaTexto<8> endereco, comando;
        Aviso aviso = Aviso::Nenhum;
        bool confirmando = false;
        Menu::EscolhaConfirmacao escolha;
        Codigo pendente{};

        bool enderecoValido(uint16_t& valor) const {
            return lerHex(endereco.texto(), digitosEndereco(protocolo), valor);
        }
        bool comandoValido(uint16_t& valor) const { return lerHex(comando.texto(), 2, valor); }

        bool editar(char c) {
            if (confirmando || foco == ProtocoloIR) return false;
            auto& campo = foco == Endereco ? endereco : comando;
            aviso = Aviso::Nenhum;
            if (c == '\b') campo.apagar();
            else if (!campo.inserir(c)) aviso = Aviso::Limite;
            return true;
        }

        Efeito aplicar(Menu::Acao acao, const Emissor& emissor) {
            using Menu::Acao;
            if (confirmando) {
                using Resultado = Menu::EscolhaConfirmacao::Resultado;
                const auto resultado = escolha.aplicar(acao);
                if (resultado == Resultado::Aguardar) return Efeito::Nenhum;
                confirmando = false;
                if (resultado == Resultado::Cancelar) return Efeito::FecharConfirmacao;
                if (emissor.pronto()) return Efeito::Transmitir;
                aviso = emissor.disponivel ? Aviso::Enviando : Aviso::EmissorIndisponivel;
                return Efeito::FecharConfirmacao;
            }
            if (acao == Acao::Voltar)
                return emissor.estado == Estado::Enviando ? Efeito::CancelarEnvio : Efeito::Sair;
            if (acao == Acao::Cima || acao == Acao::Baixo) {
                foco = Campo((foco + (acao == Acao::Cima ? Total - 1 : 1)) % Total);
                aviso = Aviso::Nenhum;
            } else if (foco == ProtocoloIR && (acao == Acao::Esquerda || acao == Acao::Direita)) {
                protocolo = protocolo == Protocolo::Nec ? Protocolo::NecEstendido : Protocolo::Nec;
                aviso = Aviso::Nenhum;
            } else if (acao == Acao::Confirmar) {
                uint16_t destino, funcao;
                if (!emissor.pronto()) aviso = emissor.disponivel ? Aviso::Enviando : Aviso::EmissorIndisponivel;
                else if (!enderecoValido(destino) || !comandoValido(funcao)) aviso = Aviso::HexInvalido;
                else {
                    pendente = {protocolo, destino, uint8_t(funcao)};
                    escolha = {};
                    confirmando = true;
                    aviso = Aviso::Nenhum;
                    return Efeito::AbrirConfirmacao;
                }
            }
            return Efeito::Nenhum;
        }
    };
}
