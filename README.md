<div align="center">

<img src="data/icon.svg" alt="" width="96">

# Waldrich Screenshot

**Screenshots in dark and light glass for KDE Plasma 6, with the tools and the keys of Flameshot.**

![KDE Plasma 6](https://img.shields.io/badge/KDE_Plasma-6-1D99F3?logo=kde&logoColor=white)
![Qt 6](https://img.shields.io/badge/Qt-6-41CD52?logo=qt&logoColor=white)
[![GPL-3.0-or-later](https://img.shields.io/badge/license-GPL--3.0--or--later-green)](LICENSE)

<a href="docs/demo.mp4"><img src="docs/demo.webp" alt="25-second tour: an area is chosen, a row is boxed and pointed at with an arrow and a text, a card number is pixelated, the box changes color from a wheel around the mouse, and the dark and light glass" width="100%"></a>

<img src="docs/dark.webp" alt="An area of the screen with a box, an arrow, a text and a pixelated number, and the tools in dark glass below it" width="860">
<img src="docs/light.webp" alt="The window of the program in light glass, wide and narrow, with the recent screenshots" width="860">

</div>

Made to sit next to [Vitro](https://github.com/jvwaldrich0/vitro), [Waldrich Calculator](https://github.com/jvwaldrich0/waldrich-calculator) and [Waldrich Disks](https://github.com/jvwaldrich0/waldrich-disks). It works with any Plasma theme, and follows your colors and accent.

- **Choose, draw and share in one place**: drag an area or, on X11, click a window. The tools appear next to it, wherever there is room.
- **Everything stays editable**: click what you drew to move it, change its color or size, or remove it. Undo and redo everything.
- **Pencil, line, arrow, rectangle, ellipse, marker, text, numbers, pixelate and invert**, with a color wheel under the right button and a loupe that picks any color of the screen.
- **What is pixelated is gone.** Its colors come only from around the area, so what was there can't be worked out from the picture.
- **Copy, save, pin to the screen or open with another program.**
- **The commands are those of Flameshot**, so your shortcuts and scripts need only another name.

## Install

You need Qt 6.9 or later, KConfig 6, KWindowSystem 6, CMake and a C++20 compiler. On Arch Linux:

```sh
sudo pacman -S --needed base-devel git cmake qt6-declarative qt6-tools kconfig kwindowsystem
git clone https://github.com/jvwaldrich0/waldrich-shot
cd waldrich-shot
./install.sh
```

It installs in `~/.local`, only for you. In the menu its name is the one of a screenshot tool in your language. `./install.sh --remove` takes it out.

To capture with a key, open System Settings → Keyboard → Shortcuts, add a command, and give it your key:

```sh
~/.local/bin/waldrich-shot gui
```

## Keyboard

| Keys | |
|---|---|
| `P` `D` `A` | Pencil, line, arrow |
| `S` `R` `C` | Rectangle, filled rectangle, ellipse |
| `M` `T` `N` | Marker, text, numbers |
| `B` `I` | Pixelate, invert colors |
| `V` | No tool, to move the area and what was drawn |
| `G` / right button | Pick a color from the screen / color wheel |
| Wheel, `+` `-` / `F` | Size / filled or not |
| Arrows | Move the area; with `Shift` resize it, with `Ctrl+Shift` on both sides |
| `Ctrl+A` | The whole screen |
| `Ctrl+Z` / `Ctrl+Shift+Z` | Undo / redo |
| `Delete` / `Ctrl+Backspace` | Remove what is chosen / everything |
| `Space` | Hide or show the tools |
| `Enter`, `Ctrl+C` | Copy |
| `Ctrl+S` / `Ctrl+Shift+S` | Save / save as |
| `Ctrl+P` / `Ctrl+O` | Pin to the screen / open with |
| `Esc` | Go back one step, and then leave |

## Command line

```sh
waldrich-shot                          # the window, with the recent screenshots
waldrich-shot gui                      # choose an area
waldrich-shot gui -d 3000 -p ~/Pictures  # after 3 seconds, saving there
waldrich-shot gui -s -c                # copy as soon as the area is chosen
waldrich-shot screen -n 0 -c           # copy the first screen
waldrich-shot full -r > all.png        # every screen, to the standard output
```

`waldrich-shot --help` lists the rest.

## How it is made

C++ and QML, with no code from Flameshot: only its tools, keys and commands. `src/grab.cpp` takes the picture (from X11, from KWin on Wayland, or else from the desktop portal), `src/board.cpp` keeps what is drawn, `src/shape.cpp` paints it, and `qml/Overlay.qml` is what you see on top of the screen. The glass is painted without shaders, so it looks the same with software rendering. `ctest --test-dir build` runs the tests after a full build.

## Status

Early, and developed on one machine: Arch Linux, Plasma 6.7, Qt 6.12, X11. On Wayland it has only been tried in a virtual session, where capturing two screens sometimes got no answer from KWin; clicking a window to choose it works only on X11. Unlike Flameshot, it has no tray icon and doesn't upload. The interface is in English, Portuguese and Spanish.

## License

[GPL-3.0-or-later](LICENSE). See [AUTHORS](AUTHORS). This is not the Flameshot project: report problems with this program here, not there.
