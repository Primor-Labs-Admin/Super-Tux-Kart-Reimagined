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
#ifndef HEADER_KART_ABILITY_HPP
#define HEADER_KART_ABILITY_HPP

#include "irrString.h"

#include <string>

class Kart;

/** Habilidade propria de cada personagem. Os dados (nome, efeito, forca,
 *  duracao e recarga) vem de data/reimagined/abilities.xml. A carga enche com
 *  o tempo e mais depressa com turbos de derrapagem e de salto. */
class KartAbility
{
public:
    enum Effect
    {
        AB_TURBO,     // arrancada forte
        AB_SHIELD,    // escudo que segura um golpe
        AB_TERRAIN,   // terreno ruim nao freia
        AB_WAVE,      // achata quem estiver em volta
        AB_NITRO,     // enche o tanque de nitro
        AB_LEAP,      // salto alto para a frente
        AB_GRIP,      // curvas mais fechadas
        AB_STEAL,     // toma nitro e velocidade de quem vai a frente
        AB_ITEM,      // ganha um item de ataque
        AB_GHOST,     // fica imune a golpes
        AB_COUNT
    };

    /** O que dizer a quem joga sobre o ultimo toque no botao. */
    enum Notice { NO_USED, NO_CHARGING, NO_TARGET, NO_NONE };

    /** Uma linha de abilities.xml. */
    struct Info
    {
        Effect              m_effect;
        irr::core::stringw  m_name;
        irr::core::stringw  m_name_pt;
        float               m_strength;
        float               m_duration;
        float               m_recharge;
    };

private:
    Kart       *m_kart;
    const Info *m_info;
    /** De 0 a 1; em 1 a habilidade pode ser usada. */
    float       m_charge;
    int         m_active_ticks;
    bool        m_was_pressed;
    /** O toque vale por um instante, para nao se perder no ar. */
    int         m_request_ticks;
    Notice      m_notice;
    int         m_notice_ticks;
    int         m_ready_ticks;
    bool        m_used;

    void notify(Notice notice);

    bool isActive(Effect e) const
                       { return m_active_ticks > 0 && m_info->m_effect == e; }
    bool activate();
    bool aiWantsToUse() const;
    Kart *getKartAhead(float max_distance) const;

public:
    KartAbility(Kart *kart);
    void  reset();
    void  update(int ticks);
    void  addCharge(float amount);

    float getCharge() const                              { return m_charge; }
    bool  isReady() const                        { return m_charge >= 1.0f; }
    bool  isRunning() const                     { return m_active_ticks > 0; }
    bool  ignoresTerrain() const              { return isActive(AB_TERRAIN); }
    bool  isGhost() const                       { return isActive(AB_GHOST); }
    float getSteerFactor() const;
    irr::core::stringw getName() const          { return getName(*m_info); }

    Notice getNotice() const
                        { return m_notice_ticks > 0 ? m_notice : NO_NONE; }
    /** Se ja foi usada nesta corrida. */
    bool wasUsed() const                                  { return m_used; }
    /** Segundos desde que a carga encheu. */
    float getReadyTime() const;
    irr::core::stringw getDescription() const
                                          { return getDescription(*m_info); }

    static const Info &getInfo(const std::string &ident,
                               const std::string &kart_type);
    static irr::core::stringw getName(const Info &info);
    /** O que a habilidade faz, em uma frase. */
    static irr::core::stringw getDescription(const Info &info);
};   // KartAbility

#endif
