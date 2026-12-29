<div align="center">

<img src="docs/hero.png" alt="Frostpane menu shown at an angle" width="100%">

# Frostpane

**A frosted-glass menu kit for Dear ImGui.**
Custom widgets, smooth animations, no shaders.

![C++17](https://img.shields.io/badge/C%2B%2B-17-111114?style=flat-square)
![Dear ImGui 1.91+](https://img.shields.io/badge/Dear%20ImGui-1.91%2B-111114?style=flat-square)
![Backend agnostic](https://img.shields.io/badge/backend-agnostic-111114?style=flat-square)

</div>

## Features

- **Glass material:** gradient light field, translucent surfaces and specular rims, all drawn with `ImDrawList`
- **Layout:** sidebar with animated accordion groups, profile card, pill tabs, two-column card grid
- **Widgets:** toggles with optional settings popup, sliders with step buttons, animated dropdowns, keybinds
- **Motion:** frame-rate independent easing on hover, toggle, slider, tab and popup transitions
- **Theming:** colours, metrics, speeds and materials in one header, with a global scale

<img src="docs/layers.png" alt="Exploded view of the sidebar, tabs and cards" width="100%">

## Quick start

1. Copy `src/` into a project that already runs Dear ImGui 1.91 or newer.
2. Add the `.cpp` files to your build.
3. Load fonts once, before the first frame:

```cpp
#include "ui_menu.h"

ui::LoadFonts("Inter-Regular.ttf", "Inter-Medium.ttf", "Inter-SemiBold.ttf");
static ui::Menu menu;
```

4. Each frame, between `ImGui::NewFrame()` and `ImGui::Render()`:

```cpp
menu.Render();
```

Fonts are not included. [Inter](https://rsms.me/inter/) matches the previews.

## Building a card

```cpp
ui::BeginColumns(fillHeight);

ui::BeginCard("Display", "How things look", &settings.enabled);
ui::ToggleRow("Compact mode", &settings.compact);
ui::SliderIntRow("Opacity", &settings.opacity, 0, 100, 1, "%d%%");

const char* const themes[] = {"Dark", "Darker"};
ui::ComboRow("Theme", &settings.theme, themes, 2);
ui::KeybindRow("Open menu", &settings.menuKey);
ui::EndCard();

ui::EndColumns();
```

Replace the placeholder categories and tabs in `ui_menu.cpp`. Search for `TODO: Wire your config here`.

<img src="docs/states.png" alt="Menu with a dropdown open" width="100%">

## Live blur (optional)

By default the glass uses a built-in light field. To blur what is really behind the menu, render a blurred copy of your scene and hand it over:

```cpp
ui::GetTheme().glass.backdrop = myBlurredTexture;
```

The blur pass depends on your graphics API and is not included.

## Files

| File | Contents |
| --- | --- |
| `ui_theme.h` | Colours, materials, metrics, fonts |
| `ui_anim.h` | Animation state and easing |
| `ui_glass.*` | Glass material and light field |
| `ui_widgets.*` | Widgets, cards, popups, navigation |
| `ui_menu.*` | Layout and placeholder pages |

## Credits

Built on [Dear ImGui](https://github.com/ocornut/imgui). Preview images are 3D compositions of renders from this code.
