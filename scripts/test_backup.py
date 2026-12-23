import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import Mock

from scripts.backup import TAMANHO_BLOCO, TAMANHO_FLASH, capturar, verificar

BLOCOS_POR_LEITURA = TAMANHO_FLASH // TAMANHO_BLOCO


class TesteBackup(unittest.TestCase):
    def setUp(self):
        temporario = TemporaryDirectory()
        self.addCleanup(temporario.cleanup)
        self.pasta = Path(temporario.name) / "backup"
        self.imagem = self.pasta / "flash.bin"

        self.chip = Mock(CHIP_NAME="ESP32-S3", IS_STUB=False, secure_download_mode=False)
        self.chip.get_secure_boot_enabled.return_value = False
        self.chip.get_flash_encryption_enabled.return_value = False
        self.chip.flash_id.return_value = 0x1740EF
        self.chip.read_mac.return_value = bytes(6)
        self.chip.read_flash.return_value = b"\xe9" * TAMANHO_BLOCO

    def test_duas_leituras_e_deteccao_de_corrupcao_posterior(self):
        capturar(self.chip, self.pasta)
        self.assertEqual(self.chip.read_flash.call_count, 2 * BLOCOS_POR_LEITURA)

        with self.imagem.open("r+b") as arquivo:
            arquivo.seek(200)
            arquivo.write(b"x")

        with self.assertRaisesRegex(ValueError, "SHA-256"):
            verificar(self.pasta)

    def test_divergencia_na_segunda_leitura_impede_finalizacao(self):
        primeira_leitura = [self.chip.read_flash.return_value] * BLOCOS_POR_LEITURA
        bloco_alterado = bytes(TAMANHO_BLOCO)
        self.chip.read_flash.side_effect = primeira_leitura + [bloco_alterado]

        with self.assertRaisesRegex(ValueError, "Divergência"):
            capturar(self.chip, self.pasta)
        self.assertFalse(self.imagem.exists())

    def test_flash_protegida_impede_leitura(self):
        self.chip.get_flash_encryption_enabled.return_value = True
        with self.assertRaisesRegex(ValueError, "Proteção ativa"):
            capturar(self.chip, self.pasta)
        self.chip.read_flash.assert_not_called()

    def test_capacidade_incorreta_impede_leitura(self):
        self.chip.flash_id.return_value = 0x1640EF
        with self.assertRaisesRegex(ValueError, "Flash diferente"):
            capturar(self.chip, self.pasta)
        self.chip.read_flash.assert_not_called()
