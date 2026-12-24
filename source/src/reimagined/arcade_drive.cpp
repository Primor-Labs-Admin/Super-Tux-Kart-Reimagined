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

#include "config/stk_config.hpp"
#include "graphics/material.hpp"
#include "karts/controller/controller.hpp"
#include "karts/kart.hpp"
#include "karts/kart_properties.hpp"
#include "karts/max_speed.hpp"
#include "karts/skidding.hpp"
#include "modes/world.hpp"
#include "physics/btKart.hpp"
#include "race/race_manager.hpp"
#include "reimagined/kart_ability.hpp"
#include "tracks/terrain_info.hpp"
#include "tracks/track.hpp"
#include "utils/log.hpp"

#include <algorithm>
#include <cmath>

namespace
{
    /** Segundos para o medidor da derrapagem encher. */
    const float GAUGE_TIME         = 0.95f;
    /** Tolerancia depois de cheio, antes de o turbo falhar. */
    const float GAUGE_LIMIT        = 1.12f;
    /** Duracao do salto ao derrapar e do botao de pulo. */
    const float HOP_TIME           = 0.26f;
    const float JUMP_TIME          = 0.46f;
    const float MAX_RESERVE        = 5.0f;
    const float BOOST_FORCE        = 420.0f;
    /** Tempo no ar que ja vale turbo ao aterrissar. */
    const float AIR_MIN            = 0.55f;
    /** Rapidez com que a velocidade segue o bico do kart, por segundo. */
    const float GRIP_NORMAL        = 11.0f;
    const float GRIP_DRIFT         = 6.0f;
    const float FALL_GRAVITY       = 1.55f;
    /** Altura maxima do chao abaixo do kart para a queda pesada. Sobre
     *  vaos a gravidade segue a original, para os saltos das pistas
     *  continuarem alcancando o outro lado. */
    const float FALL_GROUND_HEIGHT = 7.0f;
}   // namespace

// ----------------------------------------------------------------------------
ArcadeDrive::ArcadeDrive(Kart *kart) : m_kart(kart)
{
    reset();
}   // ArcadeDrive

// ----------------------------------------------------------------------------
void ArcadeDrive::reset()
{
    m_gauge             = 0.0f;
    m_chain             = 0;
    m_spent             = false;
    m_was_drifting      = false;
    m_was_drift_pressed = false;
    m_was_jump_pressed  = false;
    m_was_tap_pressed   = false;
    m_air_ticks         = 0;
    m_reserve_speed     = 0.0f;
    switch (RaceManager::get()->getDifficulty())
    {
    case RaceManager::DIFFICULTY_EASY:   m_ai_tap = 0.60f; break;
    case RaceManager::DIFFICULTY_MEDIUM: m_ai_tap = 0.72f; break;
    case RaceManager::DIFFICULTY_HARD:   m_ai_tap = 0.84f; break;
    default:                             m_ai_tap = 0.94f; break;
    }
}   // reset

// ----------------------------------------------------------------------------
bool ArcadeDrive::isDrifting() const
{
    const Skidding::SkidState s = m_kart->getSkidding()->getSkidState();
    return s == Skidding::SKID_ACCUMULATE_LEFT ||
           s == Skidding::SKID_ACCUMULATE_RIGHT;
}   // isDrifting

// ----------------------------------------------------------------------------
bool ArcadeDrive::hasPhysicalHop() const
{
    return m_kart->getController() &&
        m_kart->getController()->isLocalPlayerController();
}   // hasPhysicalHop

// ----------------------------------------------------------------------------
float ArcadeDrive::getReserve() const
{
    const int ticks =
        m_kart->getSpeedIncreaseTicksLeft(MaxSpeed::MS_INCREASE_SKIDDING);
    return ticks > 0 ? stk_config->ticks2Time(ticks) : 0.0f;
}   // getReserve

// ----------------------------------------------------------------------------
unsigned int ArcadeDrive::getSparkLevel() const
{
    if (getReserve() > 0.0f) return 2;
    if (!isDrifting() || m_spent) return 0;
    return m_gauge >= ZONE_START ? 2 : 1;
}   // getSparkLevel

// ----------------------------------------------------------------------------
void ArcadeDrive::addBoost(float speed, float seconds)
{
    const float reserve = getReserve();
    // Um turbo fraco nao derruba um forte que ainda esta valendo
    m_reserve_speed = reserve > 0.0f ? std::max(m_reserve_speed, speed)
                                     : speed;
    const float total = std::min(reserve + seconds, MAX_RESERVE);
    m_kart->instantSpeedIncrease(MaxSpeed::MS_INCREASE_SKIDDING,
        m_reserve_speed, speed * 0.6f, BOOST_FORCE,
        stk_config->time2Ticks(total), stk_config->time2Ticks(0.9f));
    m_kart->showZipperFire();
    Log::verbose("ArcadeDrive", "%s ganhou %.2f s de turbo, reserva %.2f s.",
        m_kart->getIdent().c_str(), seconds, total);
}   // addBoost

// ----------------------------------------------------------------------------
float ArcadeDrive::getGravityFactor() const
{
    if (m_kart->isOnGround() || m_kart->getKartAnimation())
        return 1.0f;
    const TerrainInfo *ti = m_kart->getTerrainInfo();
    // Materiais com gravidade propria (loopings, paredes) ficam como estao
    if (!ti->getMaterial() || ti->getMaterial()->hasGravity() ||
        ti->getMaterial()->isDriveReset())
        return 1.0f;
    if (m_kart->getVelocity().getY() >= 0.0f ||
        ti->getHoT() < m_kart->getXYZ().getY() - FALL_GROUND_HEIGHT)
        return 1.0f;
    return FALL_GRAVITY;
}   // getGravityFactor

// ----------------------------------------------------------------------------
/** Salto que dura os segundos dados em chao plano. */
void ArcadeDrive::hop(float seconds)
{
    if (!hasPhysicalHop() || !m_kart->isOnGround() ||
        m_kart->getKartAnimation())
        return;
    const float v = Track::getCurrentTrack()->getGravity() * 0.5f * seconds;
    btRigidBody *body = m_kart->getBody();
    const Vec3 up = m_kart->getTrans().getBasis().getColumn(1);
    body->applyCentralImpulse(up * (v / body->getInvMass()));
}   // hop

// ----------------------------------------------------------------------------
void ArcadeDrive::updateHop()
{
    const bool drift =
        m_kart->getControls().getSkidControl() != KartControl::SC_NONE;
    const bool jump = m_kart->getControls().getJump();
    // Durante a derrapagem o botao de pulo marca o turbo, em updateDrift
    if (jump && !m_was_jump_pressed && !isDrifting())
        hop(JUMP_TIME);
    else if (drift && !m_was_drift_pressed && m_kart->getSpeed() > 2.0f)
        hop(HOP_TIME);
    m_was_drift_pressed = drift;
    m_was_jump_pressed  = jump;
}   // updateHop

// ----------------------------------------------------------------------------
void ArcadeDrive::updateDrift(float dt)
{
    const bool tap_pressed = m_kart->getControls().getJump();
    if (!isDrifting())
    {
        m_was_drifting      = false;
        m_gauge             = 0.0f;
        m_chain             = 0;
        m_spent             = false;
        m_was_tap_pressed = tap_pressed;
        return;
    }
    if (!m_was_drifting)
    {
        m_was_drifting = true;
        m_gauge        = 0.0f;
        m_chain        = 0;
        m_spent        = false;
        // Pulo ja apertado ao entrar na curva nao conta como toque
        m_was_tap_pressed = tap_pressed;
    }
    if (m_spent)
    {
        m_was_tap_pressed = tap_pressed;
        return;
    }

    m_gauge += dt / GAUGE_TIME;
    bool tap = tap_pressed && !m_was_tap_pressed;
    if (!m_kart->getController()->isPlayerController())
        tap = m_gauge >= m_ai_tap;
    m_was_tap_pressed = tap_pressed;

    if (m_gauge > GAUGE_LIMIT || (tap && m_gauge < ZONE_START))
    {
        m_spent = true;
        m_gauge = 0.0f;
        return;
    }
    if (!tap) return;

    // Quanto mais perto de cheio, mais forte e mais longo
    const float precision = std::min(
        (m_gauge - ZONE_START) / (1.0f - ZONE_START), 1.0f);
    m_chain++;
    addBoost(3.5f + 1.0f * m_chain + 1.5f * precision,
             0.55f + 0.25f * m_chain + 0.35f * precision);
    if (KartAbility *ability = m_kart->getAbility())
        ability->addCharge(0.06f + 0.06f * precision);
    m_gauge = 0.0f;
    if (m_chain >= MAX_CHAIN) m_spent = true;
}   // updateDrift

// ----------------------------------------------------------------------------
void ArcadeDrive::updateAir(int ticks)
{
    if (m_kart->getKartAnimation() || m_kart->isFlying())
    {
        m_air_ticks = 0;
        return;
    }
    if (!m_kart->isOnGround())
    {
        m_air_ticks += ticks;
        return;
    }
    const float air = stk_config->ticks2Time(m_air_ticks);
    m_air_ticks = 0;
    if (air < AIR_MIN || m_kart->getSpeed() < 5.0f) return;
    addBoost(5.0f, std::min(0.5f + (air - AIR_MIN), 1.5f));
    if (KartAbility *ability = m_kart->getAbility())
        ability->addCharge(0.08f);
}   // updateAir

// ----------------------------------------------------------------------------
/** Faz a velocidade acompanhar o bico do kart sem perder modulo. E o que da a
 *  sensacao de pneu agarrado: a curva muda a direcao, nao a velocidade. */
void ArcadeDrive::updateGrip(float dt)
{
    if (!m_kart->isOnGround() || m_kart->getKartAnimation() ||
        m_kart->isBouncingBack())
        return;
    btRigidBody *body = m_kart->getBody();
    btVector3 up = -body->getGravity();
    if (up.length2() < 0.01f) return;
    up.normalize();

    const btVector3 v = body->getLinearVelocity();
    const btVector3 v_up = up * v.dot(up);
    const btVector3 v_flat = v - v_up;
    const float speed = v_flat.length();
    if (speed < 4.0f) return;

    btVector3 nose = m_kart->getTrans().getBasis().getColumn(2);
    nose -= up * nose.dot(up);
    if (nose.length2() < 0.01f) return;
    nose.normalize();
    const btVector3 dir = v_flat / speed;
    // De re, ou atravessado por uma batida: deixa a fisica original resolver
    if (dir.dot(nose) < 0.6f) return;

    const float rate = isDrifting() ? GRIP_DRIFT : GRIP_NORMAL;
    btVector3 new_dir = dir.lerp(nose, std::min(rate * dt, 1.0f));
    new_dir.normalize();
    body->setLinearVelocity(new_dir * speed + v_up);
}   // updateGrip

// ----------------------------------------------------------------------------
void ArcadeDrive::update(int ticks)
{
    if (World::getWorld()->isStartPhase()) return;
    const float dt = stk_config->ticks2Time(ticks);
    updateHop();
    updateDrift(dt);
    updateAir(ticks);
    updateGrip(dt);
}   // update
