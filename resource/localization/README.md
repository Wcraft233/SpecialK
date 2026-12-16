# Special K UI Localization

Special K's ImGui labels are translated in one place by
`SK::Localization::Translate` (`include/SpecialK/localization.h`).  The ImGui
label functions call the translator automatically, so existing call sites keep
using their English source strings as stable translation keys.

## Supported languages

| Config value (`[ImGui.Global] Language`) | Language | Default |
| --- | --- | --- |
| `zh-CN` | Simplified Chinese (简体中文) | yes |
| `en` | English | no |

The language can also be changed at runtime from the **Language / 语言** menu
in Special K's menu bar.  The choice is stored in the shared INI file under
`[ImGui.Global] Language`.

## Adding or changing strings

1. Edit `resource/localization/zh-CN.json`.
2. Regenerate the compiled-in table:

   ```bat
   python tools\localization\generate_zh_cn.py
   ```

3. Commit both the JSON and the generated
   `include/SpecialK/localization/zh-CN.inl`.

The generated header is ASCII-only (Chinese characters are emitted as UTF-8
octal escapes), so the build does not depend on the compiler's source charset.

Keys must be the visible English label without leading/trailing whitespace, icon
glyphs, or ImGui `##` / `###` ID suffixes.  The translator preserves those parts
when it substitutes the Chinese text.  Format placeholders (`%s`, `%lu`, ...)
must be kept identical.  The generator rejects duplicate keys, padded keys,
`##` in keys, and changed `printf` placeholders.

## Font coverage

`SK_ImGui_LoadFonts` merges every character in this table into the Chinese font
glyph range in addition to ImGui's "Simplified Chinese Common" range.  This is
required because that stock range omits common UI characters such as 帧, 屏, 渲,
流, 频, 轮, 廓, 扳, 崩, 溃, 拟, 昵, 馈, 阈, 逻 and 辑.
