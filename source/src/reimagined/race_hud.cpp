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
#include "input/device_manager.hpp"
#include "input/input_device.hpp"
#include "input/input_manager.hpp"
#include "karts/controller/controller.hpp"
#include "karts/kart.hpp"
#include "reimagined/arcade_drive.hpp"
#include "reimagined/kart_ability.hpp"
#include "reimagined/reimagined.hpp"
#include "states_screens/state_manager.hpp"

#include <algorithm>
#include <cmath>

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
    /** Nome do botao que faz a acao, no aparelho que esta em uso. */
    core::stringw getKey(const Kart *kart, PlayerAction action)
    {
        DeviceManager *devices = input_manager->getDeviceManager();
        const unsigned players = StateManager::get()->activePlayerCount();
        for (unsigned i = 0; i < players; i++)
        {
            StateManager::ActivePlayer *player =
                StateManager::get()->getActivePlayer(i);
            if (!player || player->getKart() != kart) continue;
            // Quem joga sozinho pode trocar de aparelho a qualquer momento
            InputDevice *device = players == 1
                ? devices->getLatestUsedDevice() : player->getDevice();
            if (!device) return L"";
            DeviceConfig *config = device->getConfiguration();
            // Sozinho, as setas tambem dirigem, mas os botoes sao os da
            // primeira metade do teclado
            if (players == 1 && config->isKeyboard() &&
                devices->getKeyboardAmount() > 0)
                config = devices->getKeyboardConfig(0);
            core::stringw key = config->getBindingAsString(action);
            if (action == PA_ABILITY && config->isGamePad())
                key = config->getBindingAsString(PA_JUMP) + L"+" + key;
            return key;
        }
        return L"";
    }   // getKey

    // ------------------------------------------------------------------------
    /** Texto com sombra, para ler sobre ceu claro ou areia. x e a borda
     *  direita, ou o centro se centered. Devolve a altura. */
    int write(const core::stringw &text, int x, int y, float scale,
              video::SColor color, bool centered)
    {
        gui::ScalableFont *font = GUIEngine::getSmallFont();
        const float old_scale = font->getScale();
        font->setScale(old_scale * scale);
        const core::dimension2du size = font->getDimension(text.c_str());
        const int x0 = centered ? x - (int)size.Width / 2
                                : x - (int)size.Width;
        const core::recti r(x0, y, x0 + size.Width, y + size.Height);
        font->draw(text, r + core::vector2di(2, 2),
                   video::SColor(200, 0, 0, 0));
        font->draw(text, r, color);
        font->setScale(old_scale);
        return size.Height;
    }   // write

    // ------------------------------------------------------------------------
    int getTextWidth(const core::stringw &text, float scale)
    {
        gui::ScalableFont *font = GUIEngine::getSmallFont();
        const float old_scale = font->getScale();
        font->setScale(old_scale * scale);
        const int width = font->getDimension(text.c_str()).Width;
        font->setScale(old_scale);
        return width;
    }   // getTextWidth

    // ------------------------------------------------------------------------
    /** Aviso no meio da tela: pronta, usada, carregando ou sem alvo. */
    void drawNotice(const Kart *kart, const KartAbility *ability,
                    const core::recti &viewport, float s)
    {
        core::stringw text;
        video::SColor color = READY;
        switch (ability->getNotice())
        {
        case KartAbility::NO_USED:
            text = ability->getName() + L"!";
            break;
        case KartAbility::NO_CHARGING:
            text = Reimagined::text(L"Still charging: ", L"Carregando: ");
            text += (int)(ability->getCharge() * 100.0f);
            text += L"%";
            color = FILL;
            break;
        case KartAbility::NO_TARGET:
            text = Reimagined::text(L"Nobody in range, charge kept",
                L"Ningu\u00e9m ao alcance, a carga continua");
            color = FILL;
            break;
        case KartAbility::NO_NONE:
        {
            if (!ability->isReady()) return;
            // Ate o primeiro uso o lembrete volta de tempos em tempos
            const float time = ability->getReadyTime();
            if (time > 4.0f && (ability->wasUsed() ||
                fmodf(time, 12.0f) > 3.0f)) return;
            const core::stringw key = getKey(kart, PA_ABILITY);
            if (key.empty()) return;
            text = Reimagined::text(L"Ability ready! Press ",
                                    L"Habilidade pronta! Aperte ") + key;
            break;
        }
        }
        const float scale = std::min(1.5f * s, 2.6f);
        const int half = getTextWidth(text, scale) / 2;
        const int pad  = (int)(10.0f * s);
        const int x    = viewport.getCenter().X;
        const int y    = viewport.UpperLeftCorner.Y +
                         (int)(viewport.getHeight() * 0.13f);
        const int height = (int)(GUIEngine::getSmallFontHeight() * scale);
        GL32_draw2DRectangle(BACK, core::recti(x - half - pad, y,
            x + half + pad, y + height));
        write(text, x, y, scale, color, true);
    }   // drawNotice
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
    int         right = viewport.LowerRightCorner.X - (int)(16.0f * scaling.X);
    // Logo acima do velocimetro
    int bottom = viewport.LowerRightCorner.Y - (int)(160.0f * scaling.Y);
    if (viewport.getWidth() > viewport.getHeight() * 5 / 2)
    {
        // Tela dividida: ali em cima ficam o relogio e as voltas
        right -= (int)(viewport.getWidth() * 0.19f);
        bottom = viewport.LowerRightCorner.Y - (int)(20.0f * scaling.Y);
    }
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
            if (gauge >= ArcadeDrive::ZONE_START)
            {
                const float scale = std::min(1.0f * s, 1.7f);
                write(getKey(kart, PA_JUMP),
                    r.UpperLeftCorner.X - gap * 2, r.getCenter().Y - (int)
                    (GUIEngine::getSmallFontHeight() * scale * 0.5f),
                    scale, IN_ZONE, false);
            }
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
        const core::stringw key = getKey(kart, PA_ABILITY);
        if (!key.empty()) text = text + L" [" + key + L"]";
        const float scale = std::min(0.9f * s, 1.5f);
        const int height = GUIEngine::getSmallFontHeight();
        write(text, right, r.UpperLeftCorner.Y - gap - (int)(height * scale),
            scale, lit ? READY : video::SColor(255, 235, 235, 235), false);
        drawNotice(kart, ability, viewport, s);
    }
}   // draw

// ----------------------------------------------------------------------------
void RaceHud::drawHelp(const AbstractKart *abstract_kart,
                       const core::recti &viewport,
                       const core::vector2df &scaling)
{
    const Kart *kart = dynamic_cast<const Kart*>(abstract_kart);
    if (!kart || !kart->getController()->isLocalPlayerController()) return;

    core::stringw lines[4];
    int count = 0;
    if (const KartAbility *ability = kart->getAbility())
    {
        lines[count++] = Reimagined::text(L"Ability: ", L"Habilidade: ")
            + ability->getName();
        lines[count++] = ability->getDescription();
        lines[count++] = Reimagined::text(
            L"When the bar on the right is full, press ",
            L"Quando a barra da direita encher, aperte ")
            + getKey(kart, PA_ABILITY);
    }
    if (kart->getArcadeDrive())
    {
        lines[count++] = Reimagined::text(L"Drift: hold ",
            L"Derrapagem: segure ") + getKey(kart, PA_DRIFT) +
            Reimagined::text(L" and tap ", L" e toque ") +
            getKey(kart, PA_JUMP) +
            Reimagined::text(L" on orange: boost",
                             L" no laranja: turbo");
    }
    if (count == 0) return;

    float scale = std::min(0.85f * std::min(scaling.X, scaling.Y), 1.6f);
    int width = 0;
    for (int i = 0; i < count; i++)
        width = std::max(width, getTextWidth(lines[i], scale));
    // Cabe tambem na tela dividida
    const float room = viewport.getWidth() * 0.9f;
    if (width > room)
    {
        scale *= room / width;
        width = (int)room;
    }
    const int step = (int)(GUIEngine::getSmallFontHeight() * scale * 1.15f);
    const int pad  = std::max(step / 3, 4);
    const int x    = viewport.getCenter().X;
    int y = viewport.LowerRightCorner.Y - step * count - pad * 3;
    GL32_draw2DRectangle(BACK, core::recti(x - width / 2 - pad * 2, y - pad,
        x + width / 2 + pad * 2, y + step * count + pad));
    for (int i = 0; i < count; i++, y += step)
        write(lines[i], x, y, scale, i == 0 ? READY : FILL, true);
}   // drawHelp

#endif   // !SERVER_ONLY
