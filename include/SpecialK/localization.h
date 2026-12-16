/**
 * This file is part of Special K.
 *
 * Special K is free software : you can redistribute it
 * and/or modify it under the terms of the GNU General Public License
 * as published by The Free Software Foundation, either version 3 of
 * the License, or (at your option) any later version.
 *
 * Special K is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Special K.
 *
 *   If not, see <http://www.gnu.org/licenses/>.
 *
**/

#pragma once

#include <string_view>

struct ImFontGlyphRangesBuilder;

namespace SK
{
  namespace Localization
  {
    enum class Language
    {
      English,
      SimplifiedChinese
    };

    // Reads the language selected in config.imgui.language.
    void SetLanguageFromConfig (void) noexcept;

    // Updates config.imgui.language; the caller is responsible for persisting
    // the config after changing the language.
    void SetLanguage (Language language) noexcept;

    Language GetLanguage (void) noexcept;
    bool     IsSimplifiedChinese (void) noexcept;

    // Translates an English UI label to the active language.  The translated
    // text is stored inside the DLL, so the returned pointer remains valid.
    // ImGui's "##ID" / "###ID" suffixes and leading icon glyphs are preserved.
    const char* Translate (const char* text) noexcept;

    // Adds every character used by the translated string table to an ImGui
    // glyph range builder.  The stock "Simplified Chinese Common" range omits
    // several characters used by this UI (framerate, screen, render, ...).
    void AddGlyphs (ImFontGlyphRangesBuilder& builder) noexcept;
  };
};

#ifndef SK_L10N
#define SK_L10N(text) SK::Localization::Translate (text)
#endif
