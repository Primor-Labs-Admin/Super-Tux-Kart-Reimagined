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

#include "reimagined/arcade_drive.hpp"
#include "reimagined/kart_ability.hpp"
#include "reimagined/reimagined.hpp"

#include "audio/sfx_manager.hpp"
#include "config/stk_config.hpp"
#include "io/file_manager.hpp"
#include "io/xml_node.hpp"
#include "items/attachment.hpp"
#include "items/powerup.hpp"
#include "items/powerup_manager.hpp"
#include "karts/controller/controller.hpp"
#include "karts/kart.hpp"
#include "karts/kart_properties.hpp"
#include "karts/max_speed.hpp"
#include "modes/world.hpp"
#include "physics/btKart.hpp"
#include "tracks/track.hpp"
#include "utils/log.hpp"
#include "utils/string_utils.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>

namespace
{
    const char *const EFFECT_NAMES[KartAbility::AB_COUNT] =
        { "turbo", "shield", "terrain", "wave", "nitro",
          "leap",  "grip",   "steal",   "item", "ghost" };

    const float WAVE_RADIUS    = 14.0f;
    const float STEAL_DISTANCE = 45.0f;

    const float REQUEST_TIME   = 0.4f;
    const float NOTICE_TIME    = 1.6f;

    typedef std::map<std::string, KartAbility::Info> InfoMap;

    /** Descricao de cada efeito, em ingles e portugues. */
    irr::core::stringw g_descriptions[KartAbility::AB_COUNT][2];

    // ------------------------------------------------------------------------
    /** O leitor de XML entrega um caractere por byte; aqui os bytes voltam a
     *  ser UTF-8, senao os acentos saem errados. */
    irr::core::stringw readText(const XMLNode *node, const char *attribute)
    {
        irr::core::stringw raw;
        node->get(attribute, &raw);
        std::string utf8;
        for (unsigned i = 0; i < raw.size(); i++)
            utf8 += (char)raw[i];
        return StringUtils::utf8ToWide(utf8);
    }   // readText

    // ------------------------------------------------------------------------
    InfoMap loadInfos()
    {
        InfoMap infos;
        const std::string path =
            file_manager->getAsset("reimagined/abilities.xml");
        std::unique_ptr<XMLNode> root(file_manager->createXMLTree(path));
        for (unsigned i = 0; root && i < root->getNumNodes(); i++)
        {
            const XMLNode *node = root->getNode(i);
            std::string kart, effect;
            node->get("kart", &kart);
            node->get("effect", &effect);
            const char *const *end = EFFECT_NAMES + KartAbility::AB_COUNT;
            const char *const *it = std::find(EFFECT_NAMES, end, effect);
            if (node->getName() == "description" && it != end)
            {
                g_descriptions[it - EFFECT_NAMES][0] =
                    readText(node, "text");
                g_descriptions[it - EFFECT_NAMES][1] =
                    readText(node, "text-pt");
                continue;
            }
            if (kart.empty() || it == end)
            {
                Log::error("KartAbility", "Entrada %d invalida em '%s'.",
                    i, path.c_str());
                continue;
            }
            KartAbility::Info info;
            info.m_effect   = (KartAbility::Effect)(it - EFFECT_NAMES);
            info.m_strength = 1.0f;
            info.m_duration = 0.0f;
            info.m_recharge = 25.0f;
            info.m_name    = readText(node, "name");
            info.m_name_pt = readText(node, "name-pt");
            node->get("strength", &info.m_strength);
            node->get("duration", &info.m_duration);
            node->get("recharge", &info.m_recharge);
            info.m_recharge = std::max(info.m_recharge, 1.0f);
            infos[kart] = info;
        }
        return infos;
    }   // loadInfos
}   // namespace

// ----------------------------------------------------------------------------
/** Karts extras, fora do elenco oficial, usam a habilidade da sua classe de
 *  peso (light, medium ou heavy). */
const KartAbility::Info &KartAbility::getInfo(const std::string &ident,
                                              const std::string &kart_type)
{
    static const InfoMap infos = loadInfos();
    static const Info fallback =
        { AB_TURBO, L"Turbo", L"Turbo", 8.0f, 1.8f, 25.0f };
    InfoMap::const_iterator it = infos.find(ident);
    if (it == infos.end()) it = infos.find(kart_type);
    return it == infos.end() ? fallback : it->second;
}   // getInfo

// ----------------------------------------------------------------------------
irr::core::stringw KartAbility::getName(const Info &info)
{
    return Reimagined::isPortuguese() && !info.m_name_pt.empty()
        ? info.m_name_pt : info.m_name;
}   // getName

// ----------------------------------------------------------------------------
irr::core::stringw KartAbility::getDescription(const Info &info)
{
    return g_descriptions[info.m_effect][Reimagined::isPortuguese() ? 1 : 0];
}   // getDescription

// ----------------------------------------------------------------------------
float KartAbility::getReadyTime() const
{
    return stk_config->ticks2Time(m_ready_ticks);
}   // getReadyTime

// ----------------------------------------------------------------------------
void KartAbility::notify(Notice notice)
{
    m_notice       = notice;
    m_notice_ticks = stk_config->time2Ticks(NOTICE_TIME);
}   // notify

// ----------------------------------------------------------------------------
KartAbility::KartAbility(Kart *kart)
           : m_kart(kart),
             m_info(&getInfo(kart->getIdent(),
                             kart->getKartProperties()->getKartType()))
{
    reset();
}   // KartAbility

// ----------------------------------------------------------------------------
void KartAbility::reset()
{
    m_charge       = 0.0f;
    m_active_ticks = 0;
    m_was_pressed  = false;
    m_request_ticks = 0;
    m_notice        = NO_NONE;
    m_notice_ticks  = 0;
    m_ready_ticks   = 0;
    m_used          = false;
}   // reset

// ----------------------------------------------------------------------------
void KartAbility::addCharge(float amount)
{
    if (m_active_ticks <= 0)
        m_charge = std::min(m_charge + amount, 1.0f);
}   // addCharge

// ----------------------------------------------------------------------------
float KartAbility::getSteerFactor() const
{
    return isActive(AB_GRIP) ? m_info->m_strength : 1.0f;
}   // getSteerFactor

// ----------------------------------------------------------------------------
/** O kart mais proximo a frente, dentro da distancia dada, ou NULL. */
Kart *KartAbility::getKartAhead(float max_distance) const
{
    World *world = World::getWorld();
    Kart *best = NULL;
    float best_distance = max_distance;
    for (unsigned i = 0; i < world->getNumKarts(); i++)
    {
        Kart *other = dynamic_cast<Kart*>(world->getKart(i));
        if (!other || other == m_kart || other->isEliminated() ||
            other->isGhostKart() || other->hasFinishedRace())
            continue;
        const Vec3 local = m_kart->getTrans().inverse()(other->getXYZ());
        const float distance = local.length();
        if (local.getZ() > 0.0f && distance < best_distance)
        {
            best = other;
            best_distance = distance;
        }
    }
    return best;
}   // getKartAhead

// ----------------------------------------------------------------------------
/** Aplica o efeito. Devolve false, sem gastar a carga, se nao houver alvo. */
bool KartAbility::activate()
{
    const float strength = m_info->m_strength;
    switch (m_info->m_effect)
    {
    case AB_TURBO:
        m_kart->instantSpeedIncrease(MaxSpeed::MS_INCREASE_ZIPPER,
            strength, strength * 0.6f, 500.0f,
            stk_config->time2Ticks(m_info->m_duration),
            stk_config->time2Ticks(1.0f));
        break;
    case AB_SHIELD:
        m_kart->getAttachment()->set(Attachment::ATTACH_BUBBLEGUM_SHIELD,
            stk_config->time2Ticks(m_info->m_duration));
        break;
    case AB_TERRAIN:
        m_kart->instantSpeedIncrease(MaxSpeed::MS_INCREASE_ZIPPER,
            strength, strength * 0.5f, 300.0f,
            stk_config->time2Ticks(m_info->m_duration),
            stk_config->time2Ticks(0.8f));
        break;
    case AB_WAVE:
    {
        World *world = World::getWorld();
        bool hit = false;
        for (unsigned i = 0; i < world->getNumKarts(); i++)
        {
            AbstractKart *other = world->getKart(i);
            if (other == m_kart || other->isEliminated() ||
                other->isGhostKart() ||
                (other->getXYZ() - m_kart->getXYZ()).length() > WAVE_RADIUS)
                continue;
            // setSquash ja respeita escudo e invulnerabilidade
            if (other->setSquash(m_info->m_duration, strength))
            {
                hit = true;
                world->kartHit(other->getWorldKartId(),
                               m_kart->getWorldKartId());
            }
        }
        if (!hit) return false;
        break;
    }
    case AB_NITRO:
        m_kart->setEnergy(std::min(m_kart->getEnergy() + strength,
            m_kart->getKartProperties()->getNitroMax()));
        break;
    case AB_LEAP:
    {
        if (!m_kart->isOnGround()) return false;
        btRigidBody *body = m_kart->getBody();
        const float v = sqrtf(2.0f * strength *
                              Track::getCurrentTrack()->getGravity());
        const btMatrix3x3 &basis = m_kart->getTrans().getBasis();
        body->applyCentralImpulse(
            (basis.getColumn(1) * v + basis.getColumn(2) * 3.0f)
            / body->getInvMass());
        break;
    }
    case AB_GRIP:
        break;
    case AB_STEAL:
    {
        Kart *target = getKartAhead(STEAL_DISTANCE);
        if (!target || target->isInvulnerable()) return false;
        if (target->isShielded())
        {
            target->decreaseShieldTime();
            break;
        }
        const float taken = std::min(target->getEnergy(), strength);
        target->setEnergy(target->getEnergy() - taken);
        m_kart->setEnergy(std::min(m_kart->getEnergy() + taken,
            m_kart->getKartProperties()->getNitroMax()));
        target->getBody()->setLinearVelocity(
            target->getBody()->getLinearVelocity() * 0.75f);
        m_kart->instantSpeedIncrease(MaxSpeed::MS_INCREASE_ZIPPER,
            6.0f, 3.0f, 300.0f, stk_config->time2Ticks(m_info->m_duration),
            stk_config->time2Ticks(0.8f));
        break;
    }
    case AB_ITEM:
        m_kart->setPowerup(m_kart->getPosition() > 1
            ? PowerupManager::POWERUP_CAKE
            : PowerupManager::POWERUP_BOWLING, (int)strength);
        break;
    case AB_GHOST:
        m_kart->setInvulnerableTicks(
            stk_config->time2Ticks(m_info->m_duration));
        m_kart->showStarEffect(m_info->m_duration);
        break;
    case AB_COUNT:
        break;
    }
    SFXManager::get()->quickSound("swap");
    Log::verbose("KartAbility", "%s usou '%s'.", m_kart->getIdent().c_str(),
        EFFECT_NAMES[m_info->m_effect]);
    return true;
}   // activate

// ----------------------------------------------------------------------------
bool KartAbility::aiWantsToUse() const
{
    if (!m_kart->isOnGround() || m_kart->hasFinishedRace()) return false;
    const bool straight = fabsf(m_kart->getControls().getSteer()) < 0.15f &&
        m_kart->getControls().getSkidControl() == KartControl::SC_NONE;
    switch (m_info->m_effect)
    {
    case AB_TURBO:
    case AB_TERRAIN: return straight && m_kart->getSpeed() > 12.0f;
    case AB_GRIP:    return !straight;
    case AB_NITRO:   return m_kart->getEnergy() < 6.0f;
    case AB_ITEM:    return m_kart->getPowerup()->getType() ==
                            PowerupManager::POWERUP_NOTHING;
    // A IA nao sabe para onde o salto a levaria
    case AB_LEAP:    return false;
    default:         return true;
    }
}   // aiWantsToUse

// ----------------------------------------------------------------------------
void KartAbility::update(int ticks)
{
    if (World::getWorld()->isStartPhase()) return;
    if (m_active_ticks > 0)
        m_active_ticks -= ticks;
    else
        addCharge(stk_config->ticks2Time(ticks) / m_info->m_recharge);

    const bool pressed = m_kart->getControls().getAbility();
    if (m_notice_ticks > 0) m_notice_ticks -= ticks;
    m_ready_ticks = isReady() ? m_ready_ticks + ticks : 0;
    bool use = m_request_ticks > 0;
    if (use) m_request_ticks -= ticks;
    if (pressed && !m_was_pressed)
    {
        use = true;
        if (isReady())
            m_request_ticks = stk_config->time2Ticks(REQUEST_TIME);
        else if (!isRunning())
            notify(NO_CHARGING);
    }
    m_was_pressed = pressed;
    if (!m_kart->getController()->isPlayerController())
        use = isReady() && aiWantsToUse();

    if (!use || !isReady() || m_kart->getKartAnimation() ||
        m_kart->isEliminated())
        return;
    if (!activate())
    {
        if (m_info->m_effect == AB_WAVE || m_info->m_effect == AB_STEAL)
            notify(NO_TARGET);
        return;
    }
    notify(NO_USED);
    m_used = true;
    m_request_ticks = 0;
    m_charge       = 0.0f;
    m_active_ticks = stk_config->time2Ticks(m_info->m_duration);
}   // update
