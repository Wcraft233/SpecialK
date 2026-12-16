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

#include <SpecialK/stdafx.h>

#include <SpecialK/localization.h>

#include <SpecialK/config.h>

#include <imgui/imgui.h>

#include <atomic>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <mutex>
#include <string>
#include <unordered_map>

struct sk_l10n_entry_s
{
  const char* key;
  const char* text;
};

#include <SpecialK/localization/zh-CN.inl>

namespace
{
  std::atomic <SK::Localization::Language>
    g_language { SK::Localization::Language::SimplifiedChinese };

  const std::unordered_map <std::string_view, const char*>&
  GetSimplifiedChineseStrings (void)
  {
    static const auto table = [] (void)
    {
      std::unordered_map <std::string_view, const char*> strings;
      strings.reserve (512);

      for (const auto& entry : kSimplifiedChineseStrings)
        strings.emplace (entry.key, entry.text);

      return strings;
    }();

    return table;
  }

  bool
  EqualsNoCase (const std::wstring& lhs, const wchar_t* rhs)
  {
    if (rhs == nullptr || lhs.size () != wcslen (rhs))
      return false;

    for (size_t i = 0; i < lhs.size (); ++i)
    {
      if (towlower (lhs [i]) != towlower (rhs [i]))
        return false;
    }

    return true;
  }

  inline bool
  IsSpace (char ch)
  {
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r';
  }

  // Skip leading whitespace and Font Awesome private-use glyphs, so
  // ICON_FA_SAVE "  File" can still match the dictionary entry for "File".
  size_t
  SkipPrefix (const char* text, size_t length)
  {
    size_t index = 0;

    for (;;)
    {
      while (index < length && IsSpace (text [index]))
        ++index;

      if (index + 2 < length)
      {
        const auto b0 = static_cast <unsigned char> (text [index]);
        const auto b1 = static_cast <unsigned char> (text [index + 1]);
        const auto b2 = static_cast <unsigned char> (text [index + 2]);

        if ((b0 == 0xEE || b0 == 0xEF) &&
            (b1 & 0xC0) == 0x80 && (b2 & 0xC0) == 0x80)
        {
          const unsigned int codepoint =
            ((b0 & 0x0Fu) << 12) |
            ((b1 & 0x3Fu) <<  6) |
             (b2 & 0x3Fu);

          if (codepoint >= 0xE000u && codepoint <= 0xF8FFu)
          {
            index += 3;
            continue;
          }
        }
      }

      break;
    }

    return index;
  }

  std::mutex
    g_composed_mutex;
  std::unordered_map <std::string, std::string>
    g_composed_strings;
}

void
SK::Localization::SetLanguageFromConfig (void) noexcept
{
  const std::wstring& language =
    config.imgui.language;

  if (EqualsNoCase (language, L"en")    ||
      EqualsNoCase (language, L"en-US") ||
      EqualsNoCase (language, L"en-GB") ||
      EqualsNoCase (language, L"english"))
  {
    g_language.store (Language::English, std::memory_order_relaxed);
  }

  else if (EqualsNoCase (language, L"zh")       ||
           EqualsNoCase (language, L"zh-CN")    ||
           EqualsNoCase (language, L"zh-Hans")  ||
           EqualsNoCase (language, L"chinese"))
  {
    g_language.store (Language::SimplifiedChinese, std::memory_order_relaxed);
  }

  // Keep the Chinese default for unknown/empty values; selecting a language
  // from the menu always writes one of the recognized values above.
  else
  {
    g_language.store (Language::SimplifiedChinese, std::memory_order_relaxed);
  }
}

void
SK::Localization::SetLanguage (Language language) noexcept
{
  g_language.store (language, std::memory_order_relaxed);

  config.imgui.language =
    (language == Language::SimplifiedChinese) ? L"zh-CN" : L"en";
}

SK::Localization::Language
SK::Localization::GetLanguage (void) noexcept
{
  return g_language.load (std::memory_order_relaxed);
}

bool
SK::Localization::IsSimplifiedChinese (void) noexcept
{
  return GetLanguage () == Language::SimplifiedChinese;
}

const char*
SK::Localization::Translate (const char* text) noexcept
{
  if (text == nullptr || text [0] == '\0' || ! IsSimplifiedChinese ())
    return text;

  const size_t full_length =
    strlen (text);

  const char* id  = strstr (text, "##");
  const size_t visible_length =
    id != nullptr ? static_cast <size_t> (id - text) : full_length;

  if (visible_length == 0)
    return text;

  const size_t core_begin =
    SkipPrefix (text, visible_length);

  size_t core_end =
    visible_length;

  while (core_end > core_begin && IsSpace (text [core_end - 1]))
    --core_end;

  if (core_end <= core_begin)
    return text;

  const auto& strings =
    GetSimplifiedChineseStrings ();

  const auto translated =
    strings.find (
      std::string_view (text + core_begin, core_end - core_begin)
    );

  if (translated == strings.end ())
    return text;

  // Common case: the entire label is in the dictionary, so the value can be
  // returned directly from the read-only table without allocating.
  if (core_begin == 0 && core_end == full_length)
    return translated->second;

  // Keep leading icon/spacing and any ImGui ID suffix intact.
  std::unique_lock <std::mutex> lock (g_composed_mutex);

  std::string key (text, full_length);

  auto cached =
    g_composed_strings.find (key);

  if (cached != g_composed_strings.end ())
    return cached->second.c_str ();

  std::string composed;
  composed.reserve (full_length + strlen (translated->second));

  composed.append (text, core_begin);
  composed.append (translated->second);
  composed.append (text + core_end, full_length - core_end);

  auto inserted =
    g_composed_strings.emplace (std::move (key), std::move (composed));

  return inserted.first->second.c_str ();
}

void
SK::Localization::AddGlyphs (ImFontGlyphRangesBuilder& builder) noexcept
{
  for (const auto& entry : GetSimplifiedChineseStrings ())
    builder.AddText (entry.second);
}
