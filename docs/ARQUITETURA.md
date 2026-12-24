# Arquitetura

O repositório segue o padrão do CTR-Renaissance: jogo em `source/`, camada nova isolada, geradores em `tools/`, testes em `tests/`. O primeiro commit de `source/` é o SuperTuxKart 1.5 sem mudanças, então o diff seguinte mostra tudo o que foi alterado.

| Parte | Onde | Muda a simulação? |
|---|---|---|
| Interruptores | `source/src/reimagined/reimagined.*` | |
| Pilotagem | `arcade_drive.*` e o bloco `<arcade>` de `source/data/kart_characteristics.xml` | Sim, só em corrida local |
| Habilidades | `kart_ability.*` e `source/data/reimagined/abilities.xml` | Sim, só em corrida local |
| Medidores | `race_hud.*` | Não |
| Relva 3D | `grass_layer.*` e `sp_reimagined_grass.*` | Não |
| Relevo e detalhe | `source/data/shaders/utils/reimagined_surface.frag` | Não |
| Cor e nitidez | `source/data/shaders/tonemap.frag` | Não |

## Pilotagem

O bloco `<arcade>` é a última camada das características do kart (base, dificuldade, classe, desvantagem, kart, arcade) e ajusta motor, massa, direção e suspensão. `ArcadeDrive` acrescenta a cada passo da física: a velocidade acompanha o bico do kart sem perder módulo, a gravidade cresce em quedas com chão a menos de 7 m, e o medidor da derrapagem concede turbo.

## Visual HD

O estado vai para todos os shaders em `u_reimagined`, no bloco `SPFogData`. Com ele em zero, os shaders seguem o caminho original. Peças de kart chegam com matiz negativo e ficam fora do relevo.

A relva nasce ao carregar a pista: cada folha cai em um triângulo do chão cuja textura é verde naquele ponto e usa essa cor. São até 280 mil folhas por pista, em trechos de 14 m, visíveis até 60 m. Ela usa gerador aleatório próprio, para não gastar os números da corrida.
