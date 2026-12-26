"""Confere se cada arquivo só inclui a própria camada ou as que estão abaixo dela."""
from pathlib import Path
import re
import sys

ORDEM = ("core", "config", "services", "ui", "app")
INCLUSAO = re.compile(r'^\s*#\s*include\s*(["<])([^">]+)[">]', re.M)


def camada(caminho):
    """Devolve a posição na ordem, ou None para arquivos fora das camadas."""
    partes = caminho.parts
    if partes == ("src", "main.cpp"):
        return len(ORDEM)
    return ORDEM.index(partes[1]) if len(partes) > 2 and partes[1] in ORDEM else None


def verificar(raiz):
    raiz = Path(raiz)
    erros = []
    arquivos = [p for base in ("include", "src") for p in (raiz / base).rglob("*") if p.suffix in (".h", ".cpp")]
    for arquivo in sorted(arquivos):
        relativo = arquivo.relative_to(raiz)
        origem = camada(relativo)
        if origem is None:
            continue
        for aspas, nome in INCLUSAO.findall(arquivo.read_text(encoding="utf-8")):
            bases = [raiz / "src", raiz / "include"]
            if aspas == '"':
                bases.insert(0, arquivo.parent)
            alvo = next((b / nome for b in bases if (b / nome).is_file()), None)
            if alvo is None:
                # Cabeçalhos de bibliotecas não pertencem ao projeto.
                if nome.split("/")[0] in ORDEM:
                    erros.append(f"{relativo.as_posix()}: {nome} não existe")
                continue
            destino = camada(alvo.resolve().relative_to(raiz.resolve()))
            if destino is not None and destino > origem:
                erros.append(f"{relativo.as_posix()}: {nome} pertence a uma camada acima")
    return erros


if __name__ == "__main__":
    encontrados = verificar(Path(__file__).resolve().parent.parent)
    print("\n".join(encontrados) or "Camadas em ordem.")
    sys.exit(bool(encontrados))
