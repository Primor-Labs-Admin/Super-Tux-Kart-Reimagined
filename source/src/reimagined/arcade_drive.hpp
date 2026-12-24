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

#ifndef HEADER_ARCADE_DRIVE_HPP
#define HEADER_ARCADE_DRIVE_HPP

class Kart;

/** Pilotagem arcade: salto no botao de derrapagem, ate tres turbos por
 *  derrapagem no tempo certo, turbo de aterrissagem, reserva de turbo que
 *  acumula, aderencia que preserva a velocidade nas curvas e queda pesada.
 *  Um objeto por kart, criado apenas quando a pilotagem arcade esta ativa. */
class ArcadeDrive
{
public:
    /** Inicio da faixa em que o turbo da derrapagem funciona. */
    static constexpr float ZONE_START = 0.55f;
    static constexpr int   MAX_CHAIN  = 3;

private:
    Kart *m_kart;

    /** Medidor da derrapagem: enche de 0 a 1, e passa do ponto acima de 1. */
    float m_gauge;
    /** Turbos ja obtidos nesta derrapagem. */
    int   m_chain;
    /** A derrapagem atual nao rende mais turbo. */
    bool  m_spent;
    bool  m_was_drifting;
    bool  m_was_boost_pressed;
    bool  m_was_hop_pressed;
    /** Momento (0 a 1) em que a IA aperta o turbo. */
    float m_ai_tap;

    int   m_air_ticks;
    /** Velocidade extra da reserva atual. */
    float m_reserve_speed;

    void updateHop();
    void updateDrift(float dt);
    void updateAir(int ticks);
    void updateGrip(float dt);

public:
    ArcadeDrive(Kart *kart);
    void  reset();
    void  update(int ticks);
    /** Soma segundos a reserva de turbo. */
    void  addBoost(float speed, float seconds);

    /** Gravidade extra na queda curta, quando ha chao logo abaixo. */
    float getGravityFactor() const;
    bool  isDrifting() const;
    /** O segundo botao serve ao turbo durante a derrapagem, nao ao nitro. */
    bool  capturesNitro() const                        { return isDrifting(); }
    /** So quem joga salta de verdade; a IA mantem o salto apenas visual. */
    bool  hasPhysicalHop() const;
    float getGauge() const                                { return m_gauge; }
    int   getChain() const                                { return m_chain; }
    bool  isSpent() const                                 { return m_spent; }
    /** Reserva de turbo restante, em segundos. */
    float getReserve() const;
    /** Cor das faiscas: 0 nenhuma, 1 enchendo, 2 no ponto. */
    unsigned int getSparkLevel() const;
};   // ArcadeDrive

#endif
