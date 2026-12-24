#!/usr/bin/env python3
"""Monta o pacote do Linux: so o que muda em relacao ao SuperTuxKart 1.5.

Uso: monta_pacote.py --bin BINARIO --oficial PASTA_DO_PACOTE_1.5 --saida X.tar.gz
"""
import argparse, filecmp, os, shutil, stat, subprocess, tarfile, tempfile

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# O pacote oficial leva outra versao destas; as demais vem com ele
BIBLIOTECAS = ("libjpeg.so.8", "libsqlite3.so.0")

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--bin", required=True)
    p.add_argument("--oficial", required=True)
    p.add_argument("--saida", required=True)
    a = p.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        base = os.path.join(tmp, "SuperTuxKart-Reimagined")
        jogo = os.path.join(base, "jogo")
        os.makedirs(os.path.join(jogo, "bin"))
        os.makedirs(os.path.join(jogo, "lib"))
        executavel = os.path.join(jogo, "bin", "supertuxkart-reimagined")
        subprocess.run(["strip", "-o", executavel, a.bin], check=True)
        for linha in subprocess.run(["ldd", a.bin], capture_output=True,
                                    text=True, check=True).stdout.splitlines():
            campos = linha.split()
            if campos[0] in BIBLIOTECAS:
                shutil.copy(campos[2], os.path.join(jogo, "lib", campos[0]))
        origem = os.path.join(RAIZ, "source", "data")
        n = 0
        for pasta, _, nomes in os.walk(origem):
            for nome in nomes:
                f = os.path.join(pasta, nome)
                rel = os.path.relpath(f, origem)
                antigo = os.path.join(a.oficial, "data", rel)
                if os.path.exists(antigo) and filecmp.cmp(f, antigo, False):
                    continue
                novo = os.path.join(jogo, "data", rel)
                os.makedirs(os.path.dirname(novo), exist_ok=True)
                shutil.copy(f, novo)
                print("  data/" + rel)
                n += 1
        shutil.copy(os.path.join(RAIZ, "tools", "jogar.sh"), jogo)
        shutil.copy(os.path.join(RAIZ, "tools", "instalar.sh"), base)
        shutil.copy(os.path.join(RAIZ, "source", "COPYING"), jogo)
        shutil.copy(os.path.join(RAIZ, "LICENCAS.md"), jogo)
        versao = subprocess.run(["git", "-C", RAIZ, "rev-parse", "HEAD"],
                                capture_output=True, text=True).stdout.strip()
        with open(os.path.join(jogo, "CODIGO_FONTE.txt"), "w") as f:
            f.write("Codigo-fonte desta versao (GPLv3 ou posterior):\n"
                    "https://github.com/Primor-Labs-Admin/"
                    f"Super-Tux-Kart-Reimagined\nCommit {versao}\n")
        for f in (executavel, os.path.join(jogo, "jogar.sh"),
                  os.path.join(base, "instalar.sh")):
            os.chmod(f, os.stat(f).st_mode | stat.S_IXUSR | stat.S_IXGRP
                     | stat.S_IXOTH)
        with tarfile.open(a.saida, "w:gz") as t:
            t.add(base, "SuperTuxKart-Reimagined")
        print(f"{n} arquivos de dados; {os.path.getsize(a.saida)} bytes")

if __name__ == "__main__":
    main()
