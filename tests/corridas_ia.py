#!/usr/bin/env python3
"""Corridas completas so com IA, sem graficos, em varias pistas.

Para cada binario informado, roda as mesmas corridas (mesma semente) e soma
tempo medio, resgates, tempo fora da pista e quem nao terminou.

Uso: corridas_ia.py --assets PASTA --data PASTA nome=binario [nome=binario]
"""
import argparse, concurrent.futures as cf, os, re, subprocess, sys, tempfile

PISTAS = ("abyss black_forest candela_city cocoa_temple cornfield_crossing "
          "fortmagma gran_paradiso_island hacienda lighthouse mines minigolf "
          "olivermath ravenbridge_mansion sandtrack scotland "
          "snowmountain snowtuxpeak stk_enterprise volcano_island xr591 "
          "zengarden").split()
# Campos: nome Skidding largada chegada tempo media topo derrapagem
# tempo_resgate resgates freadas tempo_batida batidas itens bananas nitro_p
# nitro_g chiclete fora
LINHA = re.compile(r"profile: (\S+) Skidding ((?:\S+ ){16}\S+)")

def corre(nome, binario, pista, a):
    with tempfile.TemporaryDirectory() as casa:
        amb = dict(os.environ, SUPERTUXKART_DATADIR=a.data,
                   SUPERTUXKART_ASSETS_DIR=a.assets, XDG_CONFIG_HOME=casa,
                   XDG_DATA_HOME=casa, XDG_CACHE_HOME=casa)
        cmd = [binario, "--no-graphics", "--no-sound",
               f"--profile-laps={a.voltas}", f"--seed={a.semente}",
               f"--numkarts={a.karts}", f"--difficulty={a.dificuldade}",
               f"--track={pista}"] + a.extra
        try:
            p = subprocess.run(cmd, env=amb, cwd=casa, capture_output=True,
                               text=True, errors="replace", timeout=a.limite)
            saida, codigo = p.stdout + p.stderr, p.returncode
        except subprocess.TimeoutExpired:
            return nome, pista, None, "nao terminou"
    linhas = [[m[1]] + m[2].split() for m in LINHA.finditer(saida)]
    if codigo or len(linhas) != a.karts:
        return nome, pista, None, f"codigo {codigo}, {len(linhas)} karts"
    if a.ver_linhas:
        return nome, pista, linhas, ""
    n = len(linhas)
    return nome, pista, dict(
        tempo=sum(float(l[3]) for l in linhas) / n,
        resgates=sum(int(l[8]) for l in linhas),
        batidas=sum(int(l[11]) for l in linhas),
        fora=sum(int(l[17]) for l in linhas)), ""

def main():
    p = argparse.ArgumentParser()
    p.add_argument("binarios", nargs="+")
    p.add_argument("--assets", required=True)
    p.add_argument("--data", required=True)
    p.add_argument("--pistas", default=",".join(PISTAS))
    p.add_argument("--voltas", type=int, default=2)
    p.add_argument("--karts", type=int, default=8)
    p.add_argument("--semente", type=int, default=7)
    p.add_argument("--dificuldade", type=int, default=2)
    p.add_argument("--limite", type=int, default=120)
    p.add_argument("--extra", nargs="*", default=[])
    p.add_argument("--ver-linhas", action="store_true")
    a = p.parse_args()
    a.data, a.assets = os.path.abspath(a.data), os.path.abspath(a.assets) + "/"
    bins = [b.split("=", 1) for b in a.binarios]
    with cf.ThreadPoolExecutor(os.cpu_count()) as ex:
        fut = [ex.submit(corre, n, os.path.abspath(b), t, a)
               for t in a.pistas.split(",") for n, b in bins]
        res = [f.result() for f in fut]
    falhas, soma = 0, {}
    for nome, pista, r, erro in res:
        if r is None:
            falhas += 1
            print(f"{pista:22}{nome:8} FALHOU: {erro}")
        elif a.ver_linhas:
            print(pista, nome, r)
        else:
            print(f"{pista:22}{nome:8} tempo {r['tempo']:7.1f}  resgates "
                  f"{r['resgates']:3}  fora {r['fora']:6}")
            s = soma.setdefault(nome, [0, 0, 0, 0])
            for i, k in enumerate(("tempo", "resgates", "fora")):
                s[i] += r[k]
            s[3] += 1
    for nome, s in soma.items():
        print(f"TOTAL {nome}: {s[3]} pistas, tempo {s[0]:.0f}, "
              f"resgates {s[1]}, fora {s[2]}")
    return 1 if falhas else 0

if __name__ == "__main__":
    sys.exit(main())
