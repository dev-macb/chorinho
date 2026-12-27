from pathlib import Path
import tempfile
import unittest

from tools.verificar_camadas import verificar


class Camadas(unittest.TestCase):
    def conferir(self, arquivos):
        with tempfile.TemporaryDirectory() as pasta:
            for nome, texto in arquivos.items():
                caminho = Path(pasta, nome)
                caminho.parent.mkdir(parents=True, exist_ok=True)
                caminho.write_text(texto, encoding="utf-8")
            return verificar(pasta)

    def test_aceita_camada_abaixo_e_biblioteca(self):
        self.assertEqual(self.conferir({
            "include/core/audio/Wav.h": "#include <stdint.h>\n",
            "src/services/audio/Som.cpp": '#include <core/audio/Wav.h>\n#include <M5Cardputer.h>\n',
            "src/main.cpp": '#include "app/Aplicacao.h"\n',
            "src/app/Aplicacao.h": "",
        }), [])

    def test_recusa_camada_acima(self):
        erros = self.conferir({
            "src/ui/Tema.h": "",
            "src/services/audio/Som.cpp": '#include "ui/Tema.h"\n',
        })
        self.assertEqual(erros, ["src/services/audio/Som.cpp: ui/Tema.h pertence a uma camada acima"])

    def test_recusa_caminho_inexistente(self):
        erros = self.conferir({"src/ui/Lista.cpp": "#include <core/Rolagem.h>\n"})
        self.assertEqual(erros, ["src/ui/Lista.cpp: core/Rolagem.h não existe"])


if __name__ == "__main__":
    unittest.main()
