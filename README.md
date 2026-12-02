# Fateless - ENB Eyebrow Fix

**Version 1.1 | Runtime 0.2.0 | Skyrim SE/AE 1.7.104 | GPL-3.0-or-later**

A native SKSE plugin that fixes unwanted dark or grey shading around the eyebrows, forehead, hairline and scalp associated with ENB subsurface scattering.

The plugin automatically corrects affected shader flags at runtime without replacing meshes, modifying ENB settings, editing saves or generating FaceGen files.

## Features

- Automatic eyebrow shader correction.
- Automatic hairline and scalp shader correction.
- Designed for both the player and NPCs.
- Supports matching vanilla and custom character meshes.
- No ESP or ESL plugins.
- No manual mesh editing.
- No external patchers.
- No additional configuration.
- No new save required.

## Requirements

- Skyrim SE/AE 1.7.104.0 (Steam)
- [SKSE 2.3.1](https://skse.silverlock.org/)
- [Address Library for SKSE Plugins v13](https://www.nexusmods.com/skyrimspecialedition/mods/32444)
- Microsoft Visual C++ Redistributable (x64)

## Version 1.1 - Hairline and Scalp Update

Version 1.1 extends the original eyebrow fix to address unwanted grey shading around affected hairlines and scalp meshes.

### Changelog

- Added runtime hairline and scalp decal corrections.
- Improved detection of custom scalp meshes.
- Preserved the original eyebrow correction.
- Added safeguards against unintended modifications to ordinary hair geometry.
- Successfully tested with vanilla and High Poly Head NPCs.
- Confirmed continued UBE eyebrow support.
- No additional dependencies.

## Installation

1. Download the compiled release from Nexus Mods or GitHub Releases.
2. Install the archive using your preferred mod manager, such as Mod Organizer 2 or Vortex.
3. Enable the mod.
4. Launch Skyrim through SKSE.

No additional configuration is required.

**Do not install the GitHub source archive through your mod manager.**

### Updating from v1.0

Simply replace the previous version with v1.1.

Do not run both versions simultaneously. A new save is not required.

## Compatibility and Testing

The original eyebrow correction has been successfully tested with:

- Vanilla character heads.
- High Poly Head (HPH).
- Ultimate Body Enhancer (UBE 2.0).
- High Poly Head NPC replacers.
- Male and female character meshes.

The updated hairline and scalp correction has been successfully tested with vanilla NPCs and a High Poly Head Lydia replacer.

Version 1.1 recorded the following results during in-game testing:

- 40 successful shader-property correction events.
- 19 hairline decal corrections.
- 0 logged warnings.
- 0 logged errors.

Repeated mesh loads may generate multiple correction events.

The plugin operates dynamically and is not restricted to specific NPC names or FormIDs.

Compatibility with every custom head, hairstyle or NPC replacer is not guaranteed. Other Skyrim runtime versions are not currently supported.

## Technical Details

The plugin uses CommonLibSSE-NG and Address Library relocations to hook NiStream and BSStream mesh loading.

It identifies affected eyebrow and hairline geometry using Hair Tint materials and alpha properties, then adds the required Vertex Alpha and ZBuffer Write shader flags.

Version 1.1 introduces additional corrections for recognized hairline geometry and eligible scalp-named geometry using hairline textures.

When both Decal and Dynamic Decal shader flags are present on eligible hairline properties, the plugin clears these flags while preserving the remaining shader properties.

Ordinary hair does not qualify for the correction merely because it uses a hairline texture.

Shader properties shared with non-target geometry within the same loaded stream are skipped. Properties shared with recognized eyebrow geometry retain their decal flags. Sharing across separate streams has not been ruled out.

Corrections are applied during mesh loading rather than on every rendered frame. No modified meshes are written to disk.

## Building from Source

### Build Requirements

- Git
- Visual Studio 2022 with Desktop development with C++
- Windows SDK
- CMake 3.25 or newer

Run `Build.ps1` using PowerShell or use the included GitHub Actions build workflow.

The build downloads pinned dependencies, compiles the plugin, runs the included policy tests and packages the resulting DLL.

The original tested release was built from [commit 2d748d1](https://github.com/LostFromLight68/ENB-Forehead-Fix/tree/2d748d1).

## Troubleshooting

The plugin log can be found at:

`Documents/My Games/Skyrim Special Edition/SKSE/ENBBrowRuntime.log`

When reporting an issue, please include:

- Your Skyrim runtime version.
- Your SKSE version.
- Your ENB preset.
- Relevant character appearance or NPC replacer mods.
- The plugin log.
- Screenshots demonstrating the issue, if possible.

The internal DLL version remains 0.2.0. The original experimental startup message is retained in the tested binary and is expected behaviour.

## Credits

- **Fateless** - Project direction, in-game testing and maintenance.
- **ChatGPT** - Code generation and development assistance.
- [CommonLibSSE-NG](https://github.com/alandtse/CommonLibSSE-NG) and its contributors.
- The SKSE development team.
- The Skyrim modding community for feedback and bug reports.

## License

GPL-3.0-or-later.

See LICENSE.txt for the full license.
