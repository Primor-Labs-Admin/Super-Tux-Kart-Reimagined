# SuperTuxKart Reimagined

**Português** | [English](README.en.md)

Versão modificada do [SuperTuxKart](https://supertuxkart.net) 1.5, com karts pesados e agarrados ao chão, turbo na derrapagem, uma habilidade para cada personagem e um visual HD que liga e desliga com uma tecla no meio da corrida. É livre e gratuita. Não é um produto oficial da equipe do SuperTuxKart.

![Escócia: original em cima, HD embaixo](docs/imagens/escocia.jpg)

## O que muda

**Pilotagem.** O kart responde rápido, gruda no chão e cai com peso. Durante a derrapagem um medidor enche: aperte o pulo na faixa laranja para ganhar turbo, até três vezes seguidas. Mais perto de cheio, mais forte. Passar do ponto perde o resto. Saltos longos dão turbo ao aterrissar.

**Habilidades.** Cada personagem tem a sua. A barra à direita enche com o tempo, e mais rápido com turbos bem dados. Quando aparecer "Habilidade pronta!", aperte F ou RB+LB. O jogo explica a habilidade na escolha do personagem e na largada.

| Personagem | Habilidade | Efeito |
|---|---|---|
| Tux | Deslize de Barriga | terreno ruim não freia, com velocidade extra |
| Gnu | Estouro da Manada | achata quem está em volta |
| Sara The Racer | Linha Perfeita | arrancada forte |
| Sara The Wizard | Feitiço de Sumiço | imune a golpes |
| Nolok | Tremor do Castelo | achata quem está em volta |
| Konqi | Fôlego de Dragão | arrancada forte |
| Kiki | Pulo de Nanquim | salto alto para a frente |
| Wilber | Traço Firme | curvas mais fechadas |
| Suzanne | Salto da Macaca | salto alto para a frente |
| Puffy | Baiacu Inflado | escudo que segura um golpe |
| Hexley | Garfada | toma nitro e velocidade de quem vai à frente |
| Beastie | Investida do Daemon | arrancada forte |
| Emule | Ponto a Ponto | toma nitro e velocidade de quem vai à frente |
| Gavroche | Arsenal da Rua | ganha um item de ataque |
| Pidgin | Mensagem Instantânea | enche o tanque de nitro |
| Adiumy | Sempre Online | escudo que segura um golpe |
| Amanda | Equilíbrio de Panda | curvas mais fechadas |
| Xue | Área Leve | enche o tanque de nitro |

**Visual HD.** Relevo e detalhe no chão e nas paredes, tirados das texturas do próprio jogo; relva 3D onde a pista já era pintada de grama; imagem mais nítida. Karts e personagens usam os modelos originais.

## Controles

São os mesmos do Presto Furioso Classic Cartoon (R16/R17).

| Ação | Controle | Teclado, jogador 1 | Teclado, jogador 2 |
|---|---|---|---|
| Acelerar / frear e ré | RT / LT | W / S | setas |
| Virar | analógico esquerdo | A / D | setas |
| Derrapar | A | Shift esquerdo | Ctrl direito |
| Pular; na derrapagem, marcar o turbo | RB | Espaço | Enter |
| **Habilidade** | **RB+LB** (ou só LB) | **F** | 7 do teclado numérico |
| Usar item | X | Z | 9 numérico |
| Defesa: usar o item para trás | B | C | 3 numérico |
| Nitro | Y | E | 0 numérico |
| Olhar para trás | L3 | Q | Backspace |
| Resgate | Back | R | Delete |
| Pausa | Start | Esc | Esc |
| Visual original ou HD | sem botão | Tab | Tab |

Jogando sozinho, as setas também dirigem. Do Presto Furioso ficaram de fora planar, buzina e girar a câmera, que não existem aqui.

Dá para mudar os botões em Opções > Controles. A pilotagem e as habilidades se desligam em Opções > Geral e ficam sempre desligadas em partidas em rede, porque os servidores oficiais simulam o jogo original.

## Instalar no Linux

O pacote traz só o que muda. O instalador usa o SuperTuxKart 1.5 oficial que você já baixou ou baixa um. Precisa de glibc 2.38 ou mais nova.

```
tar -xzf SuperTuxKart-Reimagined-linux-x86_64.tar.gz
sh SuperTuxKart-Reimagined/instalar.sh
~/Jogos/SuperTuxKart-Reimagined/jogar.sh
```

As configurações ficam em uma pasta própria; as do SuperTuxKart normal não são tocadas.

## Compilar

Dependências: as do SuperTuxKart, em [source/INSTALL.md](source/INSTALL.md).

```
cmake -S source -B build -DCMAKE_BUILD_TYPE=Release -DCHECK_ASSETS=OFF -DNO_SHADERC=ON -DUSE_WIIUSE=OFF -DBUILD_RECORDER=OFF
cmake --build build -j
python3 tools/monta_pacote.py --bin build/bin/supertuxkart --oficial PASTA_DO_STK_1.5 --saida pacote.tar.gz
```

## Documentação

[Arquitetura](docs/ARQUITETURA.md) · [Decisões](docs/DECISOES_TECNICAS.md) · [Problemas conhecidos](docs/PROBLEMAS_CONHECIDOS.md) · [Testes](docs/TESTES_REALIZADOS.md) · [Licenças](LICENCAS.md)
