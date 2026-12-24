//  SuperTuxKart Reimagined - camada de pilotagem, habilidades e visual HD
//  Copyright (C) 2026 Primor Labs
//
//  This program is free software; you can redistribute it and/or
//  modify it under the terms of the GNU General Public License
//  as published by the Free Software Foundation; either version 3
//  of the License, or (at your option) any later version.
//
//  This program is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.
#ifndef HEADER_RACE_HUD_HPP
#define HEADER_RACE_HUD_HPP

#include <rect.h>

class AbstractKart;

/** Medidores da camada Reimagined: derrapagem com a faixa do turbo marcada,
 *  reserva de turbo e carga da habilidade com o botao que a dispara. */
namespace RaceHud
{
    void draw(const AbstractKart *kart, const irr::core::recti &viewport,
              const irr::core::vector2df &scaling);
    /** Quadro da largada: o que a habilidade faz e que botoes usar. */
    void drawHelp(const AbstractKart *kart, const irr::core::recti &viewport,
                  const irr::core::vector2df &scaling);
}   // namespace RaceHud

#endif
