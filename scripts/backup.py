"""Copia a flash pela ROM do ESP32-S3 e confirma os dados com uma segunda leitura."""

import argparse
import hashlib
import json
import os
import sys
from datetime import datetime, timezone
from pathlib import Path

from serial.tools.list_ports import comports

# Usamos o esptool instalado pelo perfil cardputer do PlatformIO.
sys.path.insert(0, str(Path.home() / ".platformio/packages/tool-esptoolpy"))
import esptool

MIB = 1024 * 1024
TAMANHO_FLASH = 8 * MIB
TAMANHO_BLOCO = 64 * 1024
USB_ESPRESSIF = (0x303A, 0x1001)
CODIGO_CAPACIDADE_8_MIB = 0x17
ASSINATURA_ESP = 0xE9


def exigir(condicao: bool, motivo: str) -> None:
    if not condicao:
        raise ValueError(motivo)


def calcular_hash(caminho: Path) -> str:
    dados = caminho.read_bytes()
    exigir(len(dados) == TAMANHO_FLASH, "Tamanho incorreto")
    exigir(dados[0] == ASSINATURA_ESP, "Cabeçalho de boot inesperado")
    return hashlib.sha256(dados).hexdigest()


def verificar(pasta: Path) -> None:
    manifesto = json.loads((pasta / "manifest.json").read_text(encoding="utf-8"))
    hash_atual = calcular_hash(pasta / "flash.bin")
    exigir(hash_atual == manifesto["sha256"], "SHA-256 divergente")
    print("Integridade verificada:", pasta)


def preparar_leitura(chip) -> int:
    exigir(chip.CHIP_NAME == "ESP32-S3" and not chip.IS_STUB, "Esperado ESP32-S3 em ROM")
    protecao_ativa = (
        chip.secure_download_mode
        or chip.get_secure_boot_enabled()
        or chip.get_flash_encryption_enabled()
    )
    exigir(not protecao_ativa, "Proteção ativa. Leitura interrompida.")

    chip.flash_spi_attach(0)
    identificador = chip.flash_id()
    codigo_capacidade = (identificador >> 16) & 0xFF
    exigir(codigo_capacidade == CODIGO_CAPACIDADE_8_MIB, "Flash diferente de 8 MiB")
    chip.flash_set_parameters(TAMANHO_FLASH)
    return identificador


def ler_blocos(chip):
    for posicao in range(0, TAMANHO_FLASH, TAMANHO_BLOCO):
        dados = chip.read_flash(posicao, TAMANHO_BLOCO)
        exigir(len(dados) == TAMANHO_BLOCO, f"Leitura incompleta em {posicao:#x}")
        yield posicao, dados

        total_lido = posicao + TAMANHO_BLOCO
        if total_lido % MIB == 0:
            print(f"{total_lido // MIB} / {TAMANHO_FLASH // MIB} MiB")


def copiar_e_conferir(chip, parcial: Path) -> None:
    print("Leitura 1/2 — copiando a flash")
    with parcial.open("xb") as arquivo:
        for _, dados in ler_blocos(chip):
            arquivo.write(dados)

    print("Leitura 2/2 — comparando com a cópia")
    with parcial.open("rb") as arquivo:
        for posicao, dados in ler_blocos(chip):
            exigir(dados == arquivo.read(TAMANHO_BLOCO), f"Divergência em {posicao:#x}")


def capturar(chip, pasta: Path) -> None:
    identificador = preparar_leitura(chip)
    mac = bytes(chip.read_mac()).hex(":")
    pasta.mkdir(parents=True, exist_ok=False)
    parcial = pasta / "flash.partial"
    copiar_e_conferir(chip, parcial)

    # Preserva o formato dos manifestos já existentes.
    manifesto = {
        "board": "Cardputer v1.1",
        "mac": mac,
        "flash_id": hex(identificador),
        "bytes": TAMANHO_FLASH,
        "sha256": calcular_hash(parcial),
        "esptool": esptool.__version__,
        "utc": datetime.now(timezone.utc).isoformat(),
    }
    parcial.rename(pasta / "flash.bin")
    (pasta / "manifest.json").write_text(json.dumps(manifesto, indent=2), encoding="utf-8")
    verificar(pasta)


def criar_backup(porta: str) -> None:
    exigir(esptool.__version__ == "4.5.1", "Revisar versão do esptool")
    portas_espressif = {
        dispositivo.device.upper()
        for dispositivo in comports()
        if (dispositivo.vid, dispositivo.pid) == USB_ESPRESSIF
    }
    exigir(porta in portas_espressif, "Porta USB Espressif não identificada")

    horario = datetime.now().strftime("%Y%m%d-%H%M%S")
    pasta = Path(os.environ["LOCALAPPDATA"]) / "Chorinho/Backups" / horario
    chip = esptool.detect_chip(porta, connect_mode="no_reset")
    try:
        capturar(chip, pasta)
    finally:
        chip._port.close()


def principal():
    analisador = argparse.ArgumentParser(description=__doc__)
    modo = analisador.add_mutually_exclusive_group(required=True)
    modo.add_argument("--porta", "--port", help="Porta USB do Cardputer, por exemplo COM3")
    modo.add_argument("--verificar", "--verify", type=Path, help="Pasta do backup existente")
    opcoes = analisador.parse_args()

    if opcoes.verificar:
        verificar(opcoes.verificar)
    else:
        criar_backup(opcoes.porta.upper())


if __name__ == "__main__":
    principal()
