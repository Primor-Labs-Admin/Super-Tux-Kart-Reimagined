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
#ifndef SERVER_ONLY

#include "reimagined/grass_layer.hpp"

#include "graphics/camera/camera.hpp"
#include "graphics/irr_driver.hpp"
#include "graphics/material.hpp"
#include "graphics/material_manager.hpp"
#include "graphics/sp/sp_mesh.hpp"
#include "graphics/sp/sp_mesh_buffer.hpp"
#include "graphics/sp/sp_mesh_node.hpp"
#include "graphics/sp/sp_texture.hpp"
#include "mini_glm.hpp"
#include "reimagined/reimagined.hpp"
#include "tracks/drive_graph.hpp"
#include "tracks/drive_node.hpp"
#include "utils/log.hpp"

#include <ICameraSceneNode.h>
#include <IImage.h>
#include <IVideoDriver.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <random>

namespace
{
    const float        CHUNK_SIZE       = 14.0f;
    /** Mesmo limite usado em sp_reimagined_grass.vert. */
    const float        VIEW_DISTANCE    = 60.0f;
    /** Distancia maxima entre a relva e o tracado da corrida. */
    const float        TRACK_DISTANCE   = 32.0f;
    const float        MAX_DENSITY      = 26.0f;
    const unsigned int MAX_BLADES       = 280000;
    const unsigned int VERTS_PER_BLADE  = 5;
    const unsigned int CHUNK_BLADES     = 65535 / VERTS_PER_BLADE;

    /** Copia reduzida da textura: cada ponto e a media de um quadrado, para
     *  a cor da folha ser a do gramado, e nao a de um pixel escuro solto. */
    class ColorMap
    {
    private:
        static const unsigned STEP = 8;
        unsigned                   m_width, m_height;
        std::vector<video::SColor> m_colors;

    public:
        ColorMap(video::IImage *image)
        {
            const core::dimension2du &d = image->getDimension();
            m_width  = std::max(d.Width  / STEP, 1u);
            m_height = std::max(d.Height / STEP, 1u);
            m_colors.reserve(m_width * m_height);
            for (unsigned y = 0; y < m_height; y++)
            {
                for (unsigned x = 0; x < m_width; x++)
                {
                    unsigned r = 0, g = 0, b = 0, n = 0;
                    for (unsigned j = y * STEP;
                         j < std::min((y + 1) * STEP, d.Height); j++)
                    {
                        for (unsigned i = x * STEP;
                             i < std::min((x + 1) * STEP, d.Width); i++)
                        {
                            const video::SColor c = image->getPixel(i, j);
                            r += c.getRed();
                            g += c.getGreen();
                            b += c.getBlue();
                            n++;
                        }
                    }
                    m_colors.emplace_back(255, r / n, g / n, b / n);
                }
            }
        }   // ColorMap
        // --------------------------------------------------------------------
        const video::SColor &get(const core::vector2df &uv) const
        {
            const float u = uv.X - std::floor(uv.X);
            const float v = uv.Y - std::floor(uv.Y);
            const unsigned x = std::min((unsigned)(u * m_width), m_width - 1);
            const unsigned y = std::min((unsigned)(v * m_height),
                                        m_height - 1);
            return m_colors[y * m_width + x];
        }   // get
    };   // ColorMap

    struct Ground
    {
        core::vector3df m_pos[3];
        core::vector2df m_uv[3];
        video::SColor   m_color[3];
        core::vector3df m_normal;
        float           m_area;
        const ColorMap *m_image;
    };

    // ------------------------------------------------------------------------
    /** A textura mostra grama neste ponto? */
    bool isGrassGreen(const video::SColor &c)
    {
        const float r = (float)c.getRed();
        const float g = (float)c.getGreen();
        const float b = (float)c.getBlue();
        return g > 50.0f && g > r * 1.02f && g > b * 1.15f;
    }   // isGrassGreen

    // ------------------------------------------------------------------------
    video::SColor sample(const Ground &g, float a, float b)
    {
        const float c = 1.0f - a - b;
        const video::SColor &t = g.m_image->get(
            g.m_uv[0] * a + g.m_uv[1] * b + g.m_uv[2] * c);
        auto tint = [&](u32 t_c, u32 c0, u32 c1, u32 c2)
        {
            const float f = (c0 * a + c1 * b + c2 * c) / 255.0f;
            return (u32)std::min(t_c * f, 255.0f);
        };
        return video::SColor(255,
            tint(t.getRed(),   g.m_color[0].getRed(),   g.m_color[1].getRed(),
                               g.m_color[2].getRed()),
            tint(t.getGreen(), g.m_color[0].getGreen(),
                               g.m_color[1].getGreen(),
                               g.m_color[2].getGreen()),
            tint(t.getBlue(),  g.m_color[0].getBlue(),  g.m_color[1].getBlue(),
                               g.m_color[2].getBlue()));
    }   // sample

    // ------------------------------------------------------------------------
    /** Quanto da densidade vale neste ponto: tudo na beira da pista, menos
     *  ao longe, nada onde o kart nunca chega perto. */
    float getTrackWeight(const core::vector3df &p)
    {
        const DriveGraph *dg = DriveGraph::get();
        if (!dg) return 1.0f;
        float best = TRACK_DISTANCE * TRACK_DISTANCE;
        for (unsigned i = 0; i < dg->getNumNodes(); i++)
        {
            const Vec3 &c = dg->getNode(i)->getCenter();
            const float dx = c.getX() - p.X, dz = c.getZ() - p.Z;
            best = std::min(best, dx * dx + dz * dz);
        }
        const float t = std::sqrt(best) / TRACK_DISTANCE;
        return t >= 1.0f ? 0.0f : core::clamp(1.5f - 1.4f * t, 0.1f, 1.0f);
    }   // getTrackWeight

    // ------------------------------------------------------------------------
    /** Junta os triangulos do chao que tem textura e estao perto da pista. */
    void collectGround(SP::SPMeshNode *node,
                       std::map<std::string,
                                std::unique_ptr<ColorMap> > *images,
                       std::vector<Ground> *ground)
    {
        node->updateAbsolutePosition();
        const core::matrix4 &trans = node->getAbsoluteTransformation();
        SP::SPMesh *mesh = node->getSPM();
        for (unsigned i = 0; mesh && i < mesh->getMeshBufferCount(); i++)
        {
            SP::SPMeshBuffer *mb = mesh->getSPMeshBuffer(i);
            const video::S3DVertexSkinnedMesh *v = mb->getSPMVertex();
            const u16 *ind = mb->getIndices();
            for (unsigned j = 0; j + 2 < mb->getIndexCount(); j += 3)
            {
                const Material *m = mb->getSTKMaterial(j);
                const std::string &shader = m->getShaderName();
                if (m->isIgnore() || m->isSurface() ||
                    (shader != "solid" && shader != "normalmap" &&
                     shader != "tillingMitigation" &&
                     shader != "verticalMapping"))
                    continue;
                Ground g;
                core::vector3df up;
                for (unsigned k = 0; k < 3; k++)
                {
                    const video::S3DVertexSkinnedMesh &s = v[ind[j + k]];
                    g.m_pos[k] = s.m_position;
                    trans.transformVect(g.m_pos[k]);
                    g.m_uv[k].X = MiniGLM::toFloat32(s.m_all_uvs[0]);
                    g.m_uv[k].Y = MiniGLM::toFloat32(s.m_all_uvs[1]);
                    g.m_color[k] = s.m_color;
                    core::vector3df vn = MiniGLM::decompressVector3(s.m_normal);
                    trans.rotateVect(vn);
                    up += vn;
                }
                core::vector3df n = (g.m_pos[1] - g.m_pos[0])
                    .crossProduct(g.m_pos[2] - g.m_pos[0]);
                g.m_area = n.getLength() * 0.5f;
                if (g.m_area < 0.01f) continue;
                g.m_normal = n / (g.m_area * 2.0f);
                // A ordem dos vertices varia entre modelos; vale a normal
                // que o autor da pista gravou
                if (g.m_normal.dotProduct(up) < 0.0f)
                    g.m_normal = -g.m_normal;
                if (g.m_normal.Y < 0.72f) continue;

                const auto &tex = mb->getSPTextures(j)[0];
                if (!tex) continue;
                auto it = images->find(tex->getPath());
                if (it == images->end())
                {
                    // Le o arquivo original: a copia do SPTexture pode ja
                    // estar em espaco linear, conforme a placa de video
                    std::unique_ptr<ColorMap> map;
                    video::IImage *image = irr_driver->getVideoDriver()
                        ->createImageFromFile(tex->getPath().c_str());
                    if (image)
                    {
                        map.reset(new ColorMap(image));
                        image->drop();
                    }
                    it = images->emplace(tex->getPath(),
                                         std::move(map)).first;
                }
                if (!it->second) continue;
                g.m_image = it->second.get();
                // Um triangulo sem verde nos pontos de prova fica de fora
                int green = 0;
                for (int a = 1; a < 6; a++)
                    for (int b = 1; a + b < 7; b++)
                        green += isGrassGreen(sample(g, a / 7.0f, b / 7.0f));
                if (green < 5) continue;
                ground->push_back(g);
            }
        }
    }   // collectGround

    // ------------------------------------------------------------------------
    void addBlade(SP::SPMeshBuffer *mb, const core::vector3df &p,
                  const core::vector3df &normal, video::SColor color,
                  std::mt19937 &rng)
    {
        std::uniform_real_distribution<float> rnd(0.0f, 1.0f);
        const float angle  = rnd(rng) * core::PI * 2.0f;
        const float height = 0.15f + 0.16f * rnd(rng);
        const float width  = 0.024f + 0.018f * rnd(rng);
        const float bend   = 0.05f + 0.11f * rnd(rng);
        const core::vector3df side(std::cos(angle) * width, 0.0f,
                                   std::sin(angle) * width);
        const core::vector3df lean(-std::sin(angle) * bend, 0.0f,
                                   std::cos(angle) * bend);
        const float tone = 0.88f + 0.3f * rnd(rng);
        color.set(255, (u32)std::min(color.getRed()   * tone, 255.0f),
                       (u32)std::min(color.getGreen() * tone, 255.0f),
                       (u32)std::min(color.getBlue()  * tone, 255.0f));

        const core::vector3df up(0.0f, height, 0.0f);
        const core::vector3df pos[5] = { p - side, p + side,
            p + up * 0.55f + lean * 0.35f - side * 0.75f,
            p + up * 0.55f + lean * 0.35f + side * 0.75f,
            p + up + lean };
        // u = altura da folha em metros, v = 0 na raiz e 1 na ponta
        const float level[5] = { 0.0f, 0.0f, 0.55f, 0.55f, 1.0f };
        const u16 base = (u16)mb->getVertexCount();
        for (int i = 0; i < 5; i++)
        {
            video::S3DVertexSkinnedMesh v;
            v.m_position = pos[i];
            // A folha recebe a luz do chao onde nasceu, para nao destoar
            v.m_normal = MiniGLM::compressVector3(normal);
            v.m_color = color;
            v.m_all_uvs[0] = MiniGLM::toFloat16(level[i] * height);
            v.m_all_uvs[1] = MiniGLM::toFloat16(level[i]);
            mb->addSPMVertex(v);
        }
        const u16 tri[9] = { 0, 1, 2, 1, 3, 2, 2, 3, 4 };
        for (int i = 0; i < 9; i += 3)
        {
            // As duas faces sao visiveis
            for (int k = 0; k < 3; k++) mb->addIndex(base + tri[i + k]);
            for (int k = 2; k >= 0; k--) mb->addIndex(base + tri[i + k]);
        }
    }   // addBlade
}   // namespace

// ----------------------------------------------------------------------------
GrassLayer::GrassLayer(const std::vector<scene::ISceneNode*> &terrain)
{
    std::map<std::string, std::unique_ptr<ColorMap> > images;
    std::vector<Ground> ground;
    for (scene::ISceneNode *node : terrain)
    {
        if (SP::SPMeshNode *spmn = dynamic_cast<SP::SPMeshNode*>(node))
            collectGround(spmn, &images, &ground);
    }

    float area = 0.0f;
    for (const Ground &g : ground) area += g.m_area;
    if (area <= 0.0f) return;

    // Semente fixa: a relva e sempre a mesma, e nao gasta os numeros
    // aleatorios da corrida
    std::mt19937 rng(20260);
    std::uniform_real_distribution<float> rnd(0.0f, 1.0f);
    typedef std::pair<int, int> Cell;
    std::map<Cell, float> weights;
    auto cellOf = [](const core::vector3df &p)
    {
        return Cell((int)std::floor(p.X / CHUNK_SIZE),
                    (int)std::floor(p.Z / CHUNK_SIZE));
    };
    auto getWeight = [&](const core::vector3df &p)
    {
        const Cell c = cellOf(p);
        auto it = weights.find(c);
        if (it != weights.end()) return it->second;
        const core::vector3df center((c.first + 0.5f) * CHUNK_SIZE, p.Y,
                                     (c.second + 0.5f) * CHUNK_SIZE);
        return weights[c] = getTrackWeight(center);
    };

    // Visita pontos sorteados na superficie; use() diz se ainda ha espaco
    auto scatter = [&](float density,
                       const std::function<void(const Ground&,
                             const core::vector3df&, video::SColor)> &use)
    {
        for (const Ground &g : ground)
        {
            const float want = g.m_area * density;
            unsigned n = (unsigned)want;
            if (rnd(rng) < want - n) n++;
            for (unsigned i = 0; i < n; i++)
            {
                float a = rnd(rng), b = rnd(rng);
                if (a + b > 1.0f) { a = 1.0f - a; b = 1.0f - b; }
                const core::vector3df p = g.m_pos[0] * a + g.m_pos[1] * b
                                        + g.m_pos[2] * (1.0f - a - b);
                if (rnd(rng) >= getWeight(p)) continue;
                const video::SColor c = sample(g, a, b);
                if (isGrassGreen(c)) use(g, p, c);
            }
        }
    };

    // Primeiro uma amostra rala mede quanta grama existe de verdade
    const float probe = std::min(0.5f, 60000.0f / area);
    unsigned hits = 0;
    scatter(probe, [&](const Ground&, const core::vector3df&, video::SColor)
        { hits++; });
    if (hits == 0) return;
    const float density = std::min(MAX_DENSITY,
        (float)MAX_BLADES * probe / (float)hits);

    std::map<Cell, std::vector<SP::SPMeshBuffer*> > cells;
    unsigned blades = 0;
    Material *material =
        material_manager->getDefaultSPMaterial("reimagined_grass");
    scatter(density, [&](const Ground &g, const core::vector3df &p,
                         video::SColor c)
    {
        std::vector<SP::SPMeshBuffer*> &list = cells[cellOf(p)];
        if (list.empty() || list.back()->getVertexCount()
            >= CHUNK_BLADES * VERTS_PER_BLADE)
        {
            list.push_back(new SP::SPMeshBuffer());
        }
        addBlade(list.back(), p, g.m_normal, c, rng);
        blades++;
    });

    for (auto &cell : cells)
    {
        for (SP::SPMeshBuffer *mb : cell.second)
        {
            SP::SPMesh *mesh = new SP::SPMesh();
            mb->setSTKMaterial(material);
            mb->recalculateBoundingBox();
            mesh->addSPMeshBuffer(mb);
            mesh->updateBoundingBox();
            Chunk chunk;
            chunk.m_center = mb->getBoundingBox().getCenter();
            chunk.m_node = dynamic_cast<SP::SPMeshNode*>(
                irr_driver->addAnimatedMesh(mesh, "reimagined_grass"));
            mesh->drop();
            if (!chunk.m_node) continue;
            chunk.m_node->setVisible(false);
            m_chunks.push_back(chunk);
        }
    }
    Log::info("GrassLayer", "%u folhas em %u trechos (%.1f por m2).", blades,
        (unsigned)m_chunks.size(), density);
}   // GrassLayer

// ----------------------------------------------------------------------------
GrassLayer::~GrassLayer()
{
    for (Chunk &chunk : m_chunks)
        irr_driver->removeNode(chunk.m_node);
}   // ~GrassLayer

// ----------------------------------------------------------------------------
void GrassLayer::update()
{
    const bool hd = Reimagined::isHD();
    const float limit = VIEW_DISTANCE + CHUNK_SIZE;
    for (Chunk &chunk : m_chunks)
    {
        bool visible = false;
        for (unsigned i = 0; hd && i < Camera::getNumCameras(); i++)
        {
            const core::vector3df p =
                Camera::getCamera(i)->getCameraSceneNode()->getPosition();
            visible |= p.getDistanceFromSQ(chunk.m_center) < limit * limit;
        }
        chunk.m_node->setVisible(visible);
    }
}   // update

#endif   // !SERVER_ONLY
