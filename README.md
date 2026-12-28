<p align="center">
  <img src="assets/frisyics-logo.png" width="180" alt="Frisyics logo">
</p>

# Frisyics

**Physics animations without the hand-keyframing.**

Frisyics is an open-source C project that turns a few simple choices — a physics preset, dimensions, and export format — into ready-to-use animation output for **Blender, Python, and the web**.

> The project is early. That is intentional: there is plenty of room for contributors to add physics, platforms, exporters, tooling, and better simulation techniques.

## What it does

Frisyics currently centers around four simulation presets:

- **Solid** — bouncing / rigid-style motion
- **Air (gas)** — drifting, rising particle motion
- **Water (liquid)** — fall, bounce and clump (cohesion) motion
- **Jelly (semisolid)** — soft, wobbly spring-blob motion

It ships as two Windows apps that share the same presets and export formats:

| App | What it is |
| --- | --- |
| `Frisyics_gui.exe` | Native Win32 window with editable parameters (radius, box width/depth/height, mass, particles, and density for Air/Water), a live preview panel, and Blender/Python/JavaScript export. |
| `Frisyics_terminal.exe` | Console app driven by plain questions with sensible defaults; exports 2D animations and has no preview panel or density field. |

The terminal CLI is designed around plain questions with sensible defaults, so pressing Enter is enough to keep moving through setup.

### Export targets

- **Blender script** — `exports/blender_animation.py`. The GUI export is 3D: every particle is keyframed inside an `HF_Bounds` wireframe cube (X = width, Y = depth, Z = height). In Blender, open **Scripting → New**, paste the script, and **Run Script**, then press SPACE. The terminal export is 2D.
- **Python animation** — `exports/animation_python.py`, a tkinter 2D view. Run with `python animation_python.py`.
- **JavaScript/web output** — `exports/animation_js.html`, a standalone canvas animation. Open it in any browser.
- **All formats at once** — choose **All three** in the app to write the Blender, Python and JavaScript files together.

## Getting started

### Windows

1. Download or clone this repository.
2. Extract the project if you downloaded the ZIP.
3. Run `Frisyics_gui.exe` for the window version (choose settings, click **Generate Preview**, then **Simulate & Export**), or `Frisyics_terminal.exe` for the console version and follow the prompts.
4. Find the generated animations in the `exports` folder.

> Windows may ask you to confirm before running a downloaded executable.

### Build from source

Requires MinGW GCC (`gcc` and `windres`). From the project folder, run `build.bat`, or run the steps manually:

```bat
windres Frisyics.rc -O coff -o Frisyics_res.o
gcc -std=c99 -Wall -O2 Frisyics_terminal.c Frisyics_res.o -lm -o Frisyics_terminal.exe
gcc -std=c99 -Wall -O2 -mwindows Frisyics_gui.c Frisyics_res.o -lm -lgdi32 -luser32 -lcomdlg32 -lcomctl32 -lole32 -o Frisyics_gui.exe
```

## Project direction

The long-term workflow is intentionally simple:

**Describe → Simulate → Adjust → Export**

The current GUI already covers **Simulate → Adjust → Export** with manual controls. A future version of Frisyics could accept an idea such as:

> A jelly cube falls from 3 metres onto a floor.

Frisyics would translate that into initial simulation parameters, preview the result, let the user tune values such as gravity, dimensions and bounciness, and then export it.

## Roadmap

The roadmap is deliberately modular so contributors can work on useful pieces without needing to understand the entire codebase.

| Idea | Difficulty | Area |
| --- | --- | --- |
| More solid presets | Easy | Physics |
| Wind preset | Easy–Medium | Physics |
| Better liquid / splash physics | Medium | Physics |
| Gravity and orbit preset | Medium | Physics |
| Magnetism preset | Medium | Physics |
| ~~Soft-body physics~~ | Hard | Physics |
| Rope / cloth simulation | Hard | Physics |
| Collision and destruction | Hard | Physics |
| Fire / particle preset | Hard | Physics |
| ~~Physics parameter editor~~ | Medium | UX |
| Browser preview before export | Medium | UX |
| Three.js exporter | Medium | Exporters |
| Godot exporter | Medium | Exporters |
| Unity exporter | Hard | Exporters |
| Unreal exporter | Hard | Exporters |
| Linux build | Medium | Platform |
| macOS build | Medium | Platform |
| Plugin / preset API | Hard | Architecture |
| Community physics presets | Medium | Ecosystem |

> Struck-through items are already implemented in the current app: Jelly provides a spring-based soft-body blob, and the GUI provides an editable parameter panel (the native preview panel covers previewing before export).

## Good first contributions

Looking for somewhere to start? These are intentionally small enough to become GitHub issues:

- Add a new solid-motion preset.
- Add a wind preset with a few configurable parameters.
- Improve CLI validation and error messages.
- Add example animations to an `examples/` directory.
- Improve documentation for one exporter.
- Test compilation on a Linux environment and document what breaks.
- Add small regression tests for existing presets.

## Bigger help wanted

These are good areas for contributors who want a deeper problem:

- **Linux and macOS support** — Frisyics currently targets Windows.
- **Soft-body solver** — make jelly-like objects react to forces and collisions more naturally.
- **Liquid simulation improvements** — improve splashes and surface behavior while keeping generation practical.
- **Three.js export** — make generated web animations easier to integrate into modern 3D sites.
- ~~**Preview system** — let users inspect a simulation before exporting it.~~
- **Preset/plugin API** — make it possible to add new physics behavior without changing the core application.

## Contributing

Contributions are welcome, including code, documentation, examples, platform testing and physics experiments.

A useful contribution flow:

1. Check the Issues tab for an existing issue.
2. Comment on the issue if you want to work on it.
3. Fork the repository and create a focused branch.
4. Keep the change small enough to review comfortably.
5. Test the existing behavior as well as your new behavior.
6. Open a pull request explaining **what changed**, **why**, and **how you tested it**.

If you want to build something from the roadmap and no issue exists yet, open an issue first so the approach can be discussed.

## Issue labels worth adding

For maintainers, these labels make the repository easier for new contributors to navigate:

- `good first issue`
- `help wanted`
- `physics`
- `exporter`
- `platform`
- `documentation`
- `bug`
- `enhancement`
- `discussion`

## Design philosophy

Frisyics should stay approachable even as the simulation system grows:

- Ask plain questions instead of exposing every parameter immediately.
- Provide useful defaults.
- Keep generated output readable and editable.
- Prefer understandable physics controls over animation jargon.
- Let advanced users go deeper without forcing beginners to do so.

## Current status

Frisyics is written in **C** and currently runs on **Windows**. It ships as a Win32 GUI app and a console app; both can generate animation output for Blender, Python and JavaScript/web workflows.

## License

Frisyics is released under the [MIT License](LICENSE).
