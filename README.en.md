# SuperTuxKart Reimagined

[Português](README.md) | **English**

A modified version of [SuperTuxKart](https://supertuxkart.net) 1.5 with heavy, grippy karts, drift boosts, one ability per character, and HD visuals you can switch on and off mid-race. Free and open source. Not an official SuperTuxKart team product.

![Scotland: original on top, HD below](docs/imagens/escocia.jpg)

## What changes

**Driving.** Karts respond quickly, stick to the ground and fall with weight. While drifting, a gauge fills: press jump inside the orange zone for a boost, up to three in a row. The closer to full, the stronger. Overshooting loses the rest. Long jumps give a boost on landing.

**Abilities.** Each character has one. The bar on the right fills over time, faster with well-timed boosts. When "Ability ready!" shows up, press F or RB+LB. The game explains the ability on the character screen and at the start line.

| Character | Ability | Effect |
|---|---|---|
| Tux | Belly Slide | rough terrain does not slow you, plus extra speed |
| Gnu | Free Stampede | flattens everyone nearby |
| Sara The Racer | Racing Line | strong burst of speed |
| Sara The Wizard | Vanishing Spell | immune to hits |
| Nolok | Castle Quake | flattens everyone nearby |
| Konqi | Dragon Breath | strong burst of speed |
| Kiki | Ink Leap | high forward leap |
| Wilber | Steady Brush | tighter cornering |
| Suzanne | Monkey Jump | high forward leap |
| Puffy | Spiny Puff | shield that absorbs one hit |
| Hexley | Fork Bomb | steals nitro and speed from the kart ahead |
| Beastie | Daemon Rush | strong burst of speed |
| Emule | Peer to Peer | steals nitro and speed from the kart ahead |
| Gavroche | Street Arsenal | grants an attack item |
| Pidgin | Instant Message | refills nitro |
| Adiumy | Always Online | shield that absorbs one hit |
| Amanda | Panda Balance | tighter cornering |
| Xue | Light Desktop | refills nitro |

**HD visuals.** Relief and detail on ground and walls, derived from the game's own textures; 3D grass where the track was already painted green; a sharper image. Karts and characters use the original models.

## Controls

The same as in Presto Furioso Classic Cartoon (R16/R17).

| Action | Gamepad | Keyboard, player 1 | Keyboard, player 2 |
|---|---|---|---|
| Accelerate / brake and reverse | RT / LT | W / S | arrows |
| Steer | left stick | A / D | arrows |
| Drift | A | left Shift | right Ctrl |
| Jump; while drifting, time the boost | RB | Space | Enter |
| **Ability** | **RB+LB** (or LB alone) | **F** | numpad 7 |
| Use item | X | Z | numpad 9 |
| Defense: use the item backwards | B | C | numpad 3 |
| Nitro | Y | E | numpad 0 |
| Look back | L3 | Q | Backspace |
| Rescue | Back | R | Delete |
| Pause | Start | Esc | Esc |
| Original or HD visuals | none | Tab | Tab |

In single player the arrows drive too. Gliding, the horn and the free camera of Presto Furioso do not exist here.

Buttons can be changed in Options > Controls. Arcade driving and abilities can be turned off in Options > General, and are always off in network games because official servers simulate the original game.

## Install on Linux

The package only holds what changes. The installer uses the official SuperTuxKart 1.5 you already have, or downloads it. Needs glibc 2.38 or newer.

```
tar -xzf SuperTuxKart-Reimagined-linux-x86_64.tar.gz
sh SuperTuxKart-Reimagined/instalar.sh
~/Jogos/SuperTuxKart-Reimagined/jogar.sh
```

Settings live in their own folder; those of a regular SuperTuxKart are left alone.

## Build

See [source/INSTALL.md](source/INSTALL.md) for dependencies and the [Portuguese README](README.md#compilar) for the commands.

Licences: [LICENCAS.md](LICENCAS.md). Code is GPLv3 or later; art keeps each author's licence.
