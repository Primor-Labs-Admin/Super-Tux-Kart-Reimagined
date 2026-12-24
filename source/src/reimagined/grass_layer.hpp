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
#ifndef HEADER_GRASS_LAYER_HPP
#define HEADER_GRASS_LAYER_HPP

#include <vector3d.h>

#include <vector>

namespace irr { namespace scene { class ISceneNode; } }
namespace SP  { class SPMeshNode; }

/** Relva em 3D sobre o chao que o proprio jogo pintou de verde. Cada folha
 *  nasce em um triangulo do terreno e usa a cor da textura naquele ponto;
 *  nada e colocado onde a textura nao mostra grama. As folhas nao entram na
 *  fisica e desaparecem quando o visual HD esta desligado. */
class GrassLayer
{
private:
    struct Chunk
    {
        SP::SPMeshNode       *m_node;
        irr::core::vector3df  m_center;
    };
    std::vector<Chunk> m_chunks;

public:
    GrassLayer(const std::vector<irr::scene::ISceneNode*> &terrain);
    ~GrassLayer();
    /** Mostra so os trechos perto de alguma camera. */
    void update();
};   // GrassLayer

#endif
