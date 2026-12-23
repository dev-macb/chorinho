"""Resume janelas completas da interface por tela, em CSV."""
import argparse
import csv
import sys
import time
from dataclasses import dataclass


@dataclass
class Resumo:
    periodo: int = 0
    completas: int = 0
    parciais: int = 0
    total: int = 0
    pico: int = 0
    maior_uso: int = 0
    minimo_livre: int | None = None

    def incluir(self, periodo, completas, parciais, total, pico, usado, minimo):
        self.periodo += periodo
        self.completas += completas
        self.parciais += parciais
        self.total += total
        self.pico = max(self.pico, pico)
        self.maior_uso = max(self.maior_uso, usado)
        if self.minimo_livre is None or minimo < self.minimo_livre:
            self.minimo_livre = minimo

    def linha(self, nome):
        desenhos = self.completas + self.parciais
        return [nome, self.periodo, self.completas, self.parciais, self.total,
                round(self.total / desenhos, 2) if desenhos else 0, self.pico,
                round(desenhos * 1000000 / self.periodo, 2) if self.periodo else 0,
                round(self.total * 100 / self.periodo, 2) if self.periodo else 0,
                self.maior_uso, self.minimo_livre]


def resumir(linhas):
    telas = {}
    inicio = tempos = None
    descartadas = incompletas = 0
    for linha in linhas:
        campos = linha.strip().split(",")
        tipo = campos[0]
        if tipo not in ("UI", "UI_T", "UI_H"):
            continue
        try:
            if tipo == "UI":
                if inicio:
                    incompletas += 1
                inicio = tempos = None
                _, indice, nome, periodo, completas, parciais = campos
                inicio = (int(indice), nome, int(periodo), int(completas), int(parciais))
                if not nome or min(inicio[2:]) < 0:
                    raise ValueError
            elif inicio and int(campos[1]) == inicio[0]:
                if tipo == "UI_T":
                    total, _, pico, _, _ = map(int, campos[2:])
                    if not 0 <= pico <= total <= inicio[2]:
                        raise ValueError
                    tempos = (total, pico)
                elif tempos:
                    usado, livre, minimo, perdas = map(int, campos[2:])
                    if min(usado, minimo, perdas) < 0 or minimo > livre:
                        raise ValueError
                    descartadas = max(descartadas, perdas)
                    _, nome, periodo, completas, parciais = inicio
                    telas.setdefault(nome, Resumo()).incluir(
                        periodo, completas, parciais, *tempos, usado, minimo)
                    inicio = tempos = None
        except (ValueError, IndexError):
            incompletas += 1
            inicio = tempos = None
    return telas, descartadas, incompletas + int(inicio is not None)


def ler_serial(porta, segundos):
    import serial
    with serial.Serial(porta, 115200, timeout=0.25) as dispositivo:
        fim = time.monotonic() + segundos
        while time.monotonic() < fim:
            yield dispositivo.readline().decode("utf-8", errors="replace")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    fonte = parser.add_mutually_exclusive_group(required=True)
    fonte.add_argument("--arquivo", help="Log serial em UTF-8")
    fonte.add_argument("--porta", help="Porta serial do Cardputer")
    parser.add_argument("--segundos", type=int, default=60)
    args = parser.parse_args()
    if args.arquivo:
        with open(args.arquivo, encoding="utf-8-sig", errors="replace") as log:
            dados = resumir(log)
    else:
        if args.segundos <= 0:
            parser.error("A duração deve ser positiva")
        dados = resumir(ler_serial(args.porta, args.segundos))
    telas, descartadas, incompletas = dados
    if descartadas or incompletas:
        print(f"Descartes acumulados no aparelho: {descartadas}. Janelas incompletas: {incompletas}.",
              file=sys.stderr)
    if not telas:
        sys.exit("Nenhuma janela completa. Confira o firmware de métricas e a duração da captura.")
    saida = csv.writer(sys.stdout, lineterminator="\n")
    saida.writerow(["tela", "periodo_us", "completas", "parciais", "total_us", "media_us",
                    "pico_us", "hz", "ocupacao_pct", "maior_heap_usado_B", "min_heap_livre_B"])
    for nome, resumo in sorted(telas.items(), key=lambda item: -item[1].total):
        saida.writerow(resumo.linha(nome))


if __name__ == "__main__":
    main()
