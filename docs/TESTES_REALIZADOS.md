# Testes realizados

Feitos em 24/12/2026, Linux na nuvem, sem placa de vídeo.

## Corridas de IA

`tests/corridas_ia.py`: 8 karts, 2 voltas, dificuldade 2 (Expert), semente 7, 21 pistas. "base" é o SuperTuxKart 1.5 sem mudanças. "fora" conta passos fora da pista. Todos os karts terminaram.

```
abyss                 base     tempo   109.4  resgates   0  fora    383
abyss                 novo     tempo   108.5  resgates   1  fora    852
black_forest          base     tempo   232.1  resgates   3  fora   2465
black_forest          novo     tempo   235.0  resgates   2  fora   2248
candela_city          base     tempo    92.9  resgates   2  fora   2517
candela_city          novo     tempo    87.3  resgates   0  fora    881
cocoa_temple          base     tempo   104.8  resgates   1  fora   1156
cocoa_temple          novo     tempo   102.9  resgates   1  fora   1273
cornfield_crossing    base     tempo   110.6  resgates   1  fora   2580
cornfield_crossing    novo     tempo   110.4  resgates   0  fora   2717
fortmagma             base     tempo    97.8  resgates   6  fora  11304
fortmagma             novo     tempo    93.8  resgates   3  fora  10803
gran_paradiso_island  base     tempo   117.3  resgates   1  fora   1762
gran_paradiso_island  novo     tempo   117.3  resgates   0  fora   1479
hacienda              base     tempo   104.6  resgates   3  fora   4209
hacienda              novo     tempo   107.3  resgates   3  fora   3672
lighthouse            base     tempo    72.5  resgates   0  fora   2518
lighthouse            novo     tempo    71.9  resgates   0  fora   1900
mines                 base     tempo   107.5  resgates  12  fora   7180
mines                 novo     tempo   106.5  resgates  10  fora   6268
minigolf              base     tempo    82.9  resgates   4  fora   8097
minigolf              novo     tempo    75.6  resgates   8  fora   8267
olivermath            base     tempo    45.1  resgates   3  fora   4337
olivermath            novo     tempo    48.3  resgates   7  fora   5944
ravenbridge_mansion   base     tempo   119.5  resgates   4  fora   8101
ravenbridge_mansion   novo     tempo   117.3  resgates   1  fora   6382
sandtrack             base     tempo   103.7  resgates   0  fora    869
sandtrack             novo     tempo   102.6  resgates   0  fora    653
scotland              base     tempo    96.8  resgates   2  fora   1437
scotland              novo     tempo    99.7  resgates   4  fora   2686
snowmountain          base     tempo    92.5  resgates   0  fora    479
snowmountain          novo     tempo    96.7  resgates   2  fora   2184
snowtuxpeak           base     tempo    82.7  resgates   1  fora   5929
snowtuxpeak           novo     tempo    90.5  resgates  10  fora  12269
stk_enterprise        base     tempo   132.4  resgates   5  fora   6485
stk_enterprise        novo     tempo   130.4  resgates   7  fora   9110
volcano_island        base     tempo   170.1  resgates   0  fora   2236
volcano_island        novo     tempo   162.3  resgates   1  fora   4837
xr591                 base     tempo   110.9  resgates   6  fora   2351
xr591                 novo     tempo   115.7  resgates  12  fora   5430
zengarden             base     tempo    64.8  resgates   3  fora   4597
zengarden             novo     tempo    65.6  resgates   4  fora   5413
TOTAL base: 21 pistas, tempo 2251, resgates 57, fora 80992
TOTAL novo: 21 pistas, tempo 2246, resgates 76, fora 95268
```

O tempo total ficou igual ao do original (diferença abaixo de 1%); resgates e saídas de pista subiram.

## HD ligado e desligado

`tests/compara_hd.py`: 4 karts, 1 volta, em Oliver's Math Class e Scotland. Colocação, tempo, velocidades, derrapagem, resgates, freadas, batidas, itens e tempo fora da pista saíram iguais. Dois campos ficam de fora (tempo em resgate e em batida) porque o próprio jogo original soma neles um valor não iniciado.

Sem quadro fixo, duas corridas iguais já diferem no mesmo modo, porque a simulação depende do ritmo dos quadros. Por isso o teste usa `--fixed-fps`.

## Habilidades

Nove efeitos foram usados pela IA em corrida. O décimo, o salto, foi acionado pelo teclado com Kiki e deu turbo na aterrissagem.

## Botões do Presto Furioso

- Teclado: acelerar, virar, três turbos seguidos com Shift e Espaço, habilidade no F, olhar para trás no Q. Sozinho, também pelas setas.
- Dois jogadores no mesmo teclado: escolha de personagem, corrida, habilidade de cada um e defesa no C (gastou um item).
- Controle virtual do SDL com botões de Xbox: dos menus até a corrida; RT, A, três turbos com RB, RB+LB, L3 e Start responderam. X, B, Y e Back não foram conferidos em corrida; a gravação dos botões está certa.
- Um `input.xml` da versão anterior foi trocado pelos botões novos ao abrir.

As 21 corridas de IA foram repetidas contra a versão anterior: todos terminaram, tempo total 2227 contra 2207, resgates 67 contra 66, fora da pista 92394 contra 88768.

## Pacote

O instalador rodou sobre o pacote oficial 1.5 em uma pasta limpa e o jogo abriu.
