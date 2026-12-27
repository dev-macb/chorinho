"""Prepara a versão reduzida do Lua antes da busca de bibliotecas do PlatformIO."""

import hashlib
from io import BytesIO
import json
from pathlib import Path
import tarfile
from tempfile import TemporaryDirectory
from urllib.request import urlopen

VERSAO = "5.4.8"
URL = f"https://www.lua.org/ftp/lua-{VERSAO}.tar.gz"
SHA256_ORIGEM = "4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae"
SHA256_FONTES = "03affb8ccd66e838573baef28f41bbefb912c2b82f80e717e0d68deaad04a05a"
EXCLUIDOS = {
    "lua.c", "luac.c", "linit.c", "liolib.c", "loslib.c", "ldblib.c",
    "loadlib.c", "lcorolib.c",
}
MANIFESTO = {
    "name": "lua",
    "version": VERSAO,
    "description": "Motor da Lua reduzido para os apps do Chorinho",
    "license": "MIT",
    "build": {"srcDir": "src"},
}


def resumo_fontes(fontes):
    resumo = hashlib.sha256()
    for nome, dados in sorted(fontes.items()):
        resumo.update(nome.encode("utf-8") + b"\0")
        resumo.update(dados.replace(b"\r\n", b"\n") + b"\0")
    return resumo.hexdigest()


def luaconf_chorinho(dados):
    bits = b"#define LUA_32BITS\t0"
    fim = b"\n\n\n\n\n#endif\n\n"
    if dados.count(bits) != 1 or not dados.endswith(fim):
        raise ValueError("luaconf.h original não corresponde ao ajuste esperado")
    limites = (
        b"/* Chorinho: limites para a pilha pequena do loop() e a pouca RAM. */\n"
        b"#undef LUAI_MAXSTACK\n"
        b"#define LUAI_MAXSTACK\t\t3000\n"
        b"#define LUAI_MAXCCALLS\t\t60\n"
        b"#define MAXCCALLS\t\t60\n"
    )
    dados = dados.replace(bits, b"#define LUA_32BITS\t1  /* Chorinho: era 0 */")
    return dados[:-len(fim)] + b"\n" + limites + fim


def baixar_fontes():
    print(f"Baixando Lua {VERSAO} de {URL}", flush=True)
    with urlopen(URL, timeout=30) as resposta:
        arquivo = resposta.read(1024 * 1024 + 1)
    if hashlib.sha256(arquivo).hexdigest() != SHA256_ORIGEM:
        raise ValueError("SHA-256 do arquivo Lua baixado não confere")

    fontes = {}
    with tarfile.open(fileobj=BytesIO(arquivo), mode="r:gz") as pacote:
        for membro in pacote.getmembers():
            partes = membro.name.split("/")
            if len(partes) != 3 or partes[:2] != [f"lua-{VERSAO}", "src"]:
                continue
            nome = partes[-1]
            if membro.isfile() and Path(nome).suffix in (".c", ".h", ".hpp") and nome not in EXCLUIDOS:
                with pacote.extractfile(membro) as fonte:
                    fontes[nome] = fonte.read()
    fontes["luaconf.h"] = luaconf_chorinho(fontes["luaconf.h"])
    if resumo_fontes(fontes) != SHA256_FONTES:
        raise ValueError("Os fontes Lua preparados diferem da versão usada pelo Chorinho")
    return fontes


def conferir_local(destino):
    try:
        fontes = {p.name: p.read_bytes() for p in (destino / "src").iterdir()}
        manifesto = json.loads((destino / "library.json").read_text(encoding="utf-8"))
        if manifesto == MANIFESTO and resumo_fontes(fontes) == SHA256_FONTES:
            return
    except (OSError, ValueError):
        pass
    raise ValueError(f"Cópia Lua incompatível em {destino}. Mova a pasta e rode o build novamente.")


def preparar_lua(diretorio_lib, licenca):
    destino = diretorio_lib / "lua"
    if destino.exists() or destino.is_symlink():
        conferir_local(destino)
        return

    fontes = baixar_fontes()
    diretorio_lib.mkdir(parents=True, exist_ok=True)
    # O PlatformIO só deve encontrar uma biblioteca completa em lib/.
    with TemporaryDirectory(prefix="chorinho-lua-", dir=diretorio_lib.parent) as staging:
        pacote = Path(staging) / "lua"
        src = pacote / "src"
        src.mkdir(parents=True)
        for nome, dados in fontes.items():
            (src / nome).write_bytes(dados)
        (pacote / "LICENSE").write_bytes(licenca.read_bytes())
        (pacote / "library.json").write_text(
            json.dumps(MANIFESTO, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
        )
        try:
            pacote.rename(destino)
        except OSError:
            if not destino.is_dir():
                raise
            # Outro ambiente pode ter concluído a preparação simultaneamente.
            conferir_local(destino)


def executar(diretorio_lib, licenca):
    try:
        preparar_lua(diretorio_lib, licenca)
    except (OSError, ValueError, tarfile.TarError, KeyError) as erro:
        raise SystemExit(f"Não foi possível preparar o Lua {VERSAO}: {erro}") from erro


if "Import" in globals():
    Import("env")
    if not env.IsCleanTarget():
        raiz = Path(env.subst("$PROJECT_DIR"))
        executar(Path(env.GetProjectConfig().get("platformio", "lib_dir")), raiz / "tools" / "lua.LICENSE")
elif __name__ == "__main__":
    raiz = Path(__file__).resolve().parents[1]
    executar(raiz / "lib", raiz / "tools" / "lua.LICENSE")
