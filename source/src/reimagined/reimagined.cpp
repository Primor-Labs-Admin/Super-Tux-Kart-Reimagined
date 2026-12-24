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

#include "reimagined/reimagined.hpp"

#include "config/user_config.hpp"
#include "graphics/sp/sp_base.hpp"
#include "network/network_config.hpp"
#include "utils/translation.hpp"

namespace Reimagined
{
// ----------------------------------------------------------------------------
bool isArcadeActive()
{
    return UserConfigParams::m_reimagined_arcade &&
        !NetworkConfig::get()->isNetworking();
}   // isArcadeActive

// ----------------------------------------------------------------------------
bool areAbilitiesActive()
{
    return UserConfigParams::m_reimagined_abilities &&
        !NetworkConfig::get()->isNetworking();
}   // areAbilitiesActive

// ----------------------------------------------------------------------------
bool isHD()
{
    return UserConfigParams::m_reimagined_hd;
}   // isHD

// ----------------------------------------------------------------------------
void toggleHD()
{
    UserConfigParams::m_reimagined_hd = !UserConfigParams::m_reimagined_hd;
#ifndef SERVER_ONLY
    SP::updateReimagined();
#endif
}   // toggleHD

bool isPortuguese()
{
    return translations &&
        translations->getCurrentLanguageNameCode().compare(0, 2, "pt") == 0;
}   // isPortuguese

irr::core::stringw text(const wchar_t *english, const wchar_t *portuguese)
{
    return isPortuguese() ? portuguese : english;
}   // text

}   // namespace Reimagined
