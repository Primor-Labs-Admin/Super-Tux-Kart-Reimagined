#!/usr/bin/env python3
"""Prova que o visual HD nao muda a corrida.

Roda a mesma corrida de IA com graficos, com o HD desligado e ligado, e
compara o resultado de cada kart: colocacao, tempo, velocidade media e
maxima, resgates, batidas, itens e tempo fora da pista. Cada quadro vale o
mesmo tempo de jogo (--fixed-fps), porque a simulacao do SuperTuxKart depende
do ritmo dos quadros mesmo no jogo original. Precisa de uma tela (DISPLAY).

Uso: compara_hd.py --bin BINARIO --assets PASTA --data PASTA [--pistas a,b]
"""
import argparse, concurrent.futures as cf, os, re, subprocess, sys, tempfile

LINHA = re.compile(r"profile: (\S+) Skidding ((?:\S+ ){16}\S+)")

def corre(a, pista, hd):
    with tempfile.TemporaryDirectory() as casa:
        amb = dict(os.environ, SUPERTUXKART_DATADIR=os.path.abspath(a.data),
                   SUPERTUXKART_ASSETS_DIR=os.path.abspath(a.assets) + "/",
                   XDG_CONFIG_HOME=casa, XDG_DATA_HOME=casa,
                   XDG_CACHE_HOME=casa)
        cmd = [os.path.abspath(a.bin), "--no-sound", "--windowed",
               "--screensize=320x240", "--profile-laps=1", "--seed=7",
               "--aiNP=tux,gnu,nolok,konqi", "--numkarts=4", "--difficulty=2",
               f"--fixed-fps={a.fps}", f"--track={pista}", f"--hd={hd}"]
        p = subprocess.run(cmd, env=amb, cwd=casa, capture_output=True,
                           text=True, errors="replace", timeout=a.limite)
    saida = p.stdout + p.stderr
    relva = re.search(r"GrassLayer: (\d+)", saida)
    # Os campos 6 e 9 (tempo em resgate e em batida) ficam de fora: o STK
    # original soma neles um valor nao iniciado, visivel tambem na versao 1.5
    karts = []
    for m in LINHA.finditer(saida):
        campos = m[2].split()
        karts.append((m[1], *campos[:6], *campos[7:9], *campos[10:]))
    return karts, int(relva[1]) if relva else 0

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--bin", required=True)
    p.add_argument("--assets", required=True)
    p.add_argument("--data", required=True)
    p.add_argument("--pistas", default="olivermath,scotland")
    p.add_argument("--fps", type=int, default=20)
    p.add_argument("--limite", type=int, default=600)
    p.add_argument("--paralelo", type=int, default=2)
    a = p.parse_args()
    pistas = a.pistas.split(",")
    with cf.ThreadPoolExecutor(a.paralelo) as ex:
        fut = {(t, h): ex.submit(corre, a, t, h) for t in pistas
               for h in (0, 1)}
        res = {k: f.result() for k, f in fut.items()}
    erros = 0
    for t in pistas:
        (orig, _), (hd, relva) = res[t, 0], res[t, 1]
        igual = len(orig) == 4 and orig == hd
        erros += not igual
        print(f"{t}: {'IGUAL' if igual else 'DIFERENTE'} "
              f"({len(orig)} karts, {relva} folhas de relva)")
        if not igual:
            print("  original:", *orig, "  hd:", *hd, sep="\n    ")
    return 1 if erros else 0

if __name__ == "__main__":
    sys.exit(main())
