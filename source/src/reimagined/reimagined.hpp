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

#ifndef HEADER_REIMAGINED_HPP
#define HEADER_REIMAGINED_HPP

#include "irrString.h"

/** Interruptores globais da camada Reimagined. A pilotagem e as habilidades
 *  mudam a simulacao, portanto ficam desligadas em partidas em rede: os
 *  servidores oficiais simulam o jogo original. O visual HD nunca altera a
 *  simulacao e pode ser trocado a qualquer momento da corrida. */
namespace Reimagined
{
    bool isArcadeActive();
    bool areAbilitiesActive();

    bool isHD();
    void toggleHD();

    bool isPortuguese();
    /** Textos proprios, que nao estao nos catalogos de traducao do STK. */
    irr::core::stringw text(const wchar_t *english, const wchar_t *portuguese);
}   // namespace Reimagined

#endif
