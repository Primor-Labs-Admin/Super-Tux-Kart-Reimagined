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

#include "reimagined/race_hud.hpp"

#include "graphics/2dutils.hpp"
#include "guiengine/engine.hpp"
#include "guiengine/scalable_font.hpp"
#include "input/device_config.hpp"
#include "input/input_device.hpp"
#include "karts/controller/controller.hpp"
#include "karts/kart.hpp"
#include "reimagined/arcade_drive.hpp"
#include "reimagined/kart_ability.hpp"
#include "states_screens/state_manager.hpp"

#include <algorithm>

using namespace irr;

namespace
{
    const video::SColor BACK   (150,  12,  14,  24);
    const video::SColor FILL   (235, 238, 238, 240);
    const video::SColor ZONE   (170, 214,  62,  30);
    const video::SColor IN_ZONE(255, 255, 122,  24);
    const video::SColor RESERVE(255,  64, 190, 255);
    const video::SColor CHARGE (235, 120, 134, 158);
    const video::SColor READY  (255, 255, 200,  40);

    // ------------------------------------------------------------------------
    /** Barra horizontal; from e to vao de 0 a 1. */
    void bar(const core::recti &r, float from, float to, video::SColor color)
    {
        const int x0 = r.UpperLeftCorner.X;
        const int w  = r.getWidth();
        from = core::clamp(from, 0.0f, 1.0f);
        to   = core::clamp(to,   0.0f, 1.0f);
        if (to <= from) return;
        GL32_draw2DRectangle(color, core::recti(
            x0 + (int)(from * w), r.UpperLeftCorner.Y,
            x0 + (int)(to   * w), r.LowerRightCorner.Y));
    }   // bar

    // ------------------------------------------------------------------------
    core::stringw getAbilityKey(const Kart *kart)
    {
        for (unsigned i = 0; i < StateManager::get()->activePlayerCount(); i++)
        {
            StateManager::ActivePlayer *player =
                StateManager::get()->getActivePlayer(i);
            if (player && player->getKart() == kart && player->getDevice())
            {
                return player->getDevice()->getConfiguration()
                    ->getBindingAsString(PA_ABILITY);
            }
        }
        return L"";
    }   // getAbilityKey
}   // namespace

// ----------------------------------------------------------------------------
void RaceHud::draw(const AbstractKart *abstract_kart,
                   const core::recti &viewport,
                   const core::vector2df &scaling)
{
    const Kart *kart = dynamic_cast<const Kart*>(abstract_kart);
    if (!kart || kart->hasFinishedRace()) return;

    const float s     = std::min(scaling.X, scaling.Y);
    const int   width = (int)(150.0f * s);
    const int   right = viewport.LowerRightCorner.X - (int)(16.0f * scaling.X);
    // Logo acima do velocimetro
    int bottom = viewport.LowerRightCorner.Y - (int)(160.0f * scaling.Y);
    const int thick = std::max((int)(8.0f * s), 5);
    const int gap   = std::max((int)(4.0f * s), 2);

    if (const ArcadeDrive *drive = kart->getArcadeDrive())
    {
        const core::recti r(right - width, bottom - thick, right, bottom);
        GL32_draw2DRectangle(BACK, core::recti(r.UpperLeftCorner.X - 2,
            r.UpperLeftCorner.Y - 2, r.LowerRightCorner.X + 2,
            r.LowerRightCorner.Y + 2));
        if (drive->isDrifting() && !drive->isSpent())
        {
            const float gauge = drive->getGauge();
            bar(r, ArcadeDrive::ZONE_START, 1.0f, ZONE);
            bar(r, 0.0f, gauge,
                gauge >= ArcadeDrive::ZONE_START ? IN_ZONE : FILL);
        }
        else
        {
            bar(r, 0.0f, drive->getReserve() / 5.0f, RESERVE);
        }
        // Um quadrado para cada turbo ja obtido nesta derrapagem
        for (int i = 0; i < drive->getChain(); i++)
        {
            const int x = r.UpperLeftCorner.X + i * (thick + gap);
            const int y = r.UpperLeftCorner.Y - thick - gap - 2;
            GL32_draw2DRectangle(IN_ZONE,
                core::recti(x, y, x + thick, y + thick));
        }
        bottom -= thick * 2 + gap * 3;
    }

    if (const KartAbility *ability = kart->getAbility())
    {
        const core::recti r(right - width, bottom - thick, right, bottom);
        GL32_draw2DRectangle(BACK, core::recti(r.UpperLeftCorner.X - 2,
            r.UpperLeftCorner.Y - 2, r.LowerRightCorner.X + 2,
            r.LowerRightCorner.Y + 2));
        const bool lit = ability->isReady() || ability->isRunning();
        bar(r, 0.0f, ability->isRunning() ? 1.0f : ability->getCharge(),
            lit ? READY : CHARGE);

        core::stringw text = ability->getName();
        if (ability->isReady())
        {
            const core::stringw key = getAbilityKey(kart);
            if (!key.empty()) text = text + L" [" + key + L"]";
        }
        gui::ScalableFont *font = GUIEngine::getSmallFont();
        const float old_scale = font->getScale();
        font->setScale(old_scale * std::min(0.62f * s, 1.0f));
        const core::dimension2du size = font->getDimension(text.c_str());
        const int y = r.UpperLeftCorner.Y - gap - (int)size.Height;
        // Sombra, para ler sobre ceu claro ou areia
        font->draw(text, core::recti(right - size.Width + 2, y + 2,
            right + 2, y + size.Height + 2), video::SColor(200, 0, 0, 0));
        font->draw(text, core::recti(right - size.Width, y, right,
            y + size.Height), lit ? READY : video::SColor(255, 235, 235, 235));
        font->setScale(old_scale);
    }
}   // draw

#endif   // !SERVER_ONLY
