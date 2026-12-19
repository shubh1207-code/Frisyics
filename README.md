# Physics Playground (C)

A beginner-friendly C app that simulates how an object behaves
in games and animations. You pick the object's **state**
(solid / air / water / jelly-like semisolid), give its
**structure and dimensions**, then choose how you want the result:

1. **Animation for Blender** – a ready-to-run Blender Python script
2. **Python code** – a runnable tkinter animation (standard library only)
3. **JavaScript code** – a single HTML file with a canvas animation
4. **All three**

## Build

```bat
build.bat
```

(or `gcc physics_app.c -o physics_app.exe`)

Run `physics_app.exe` and follow the menus – defaults are shown in
brackets, just press Enter to accept them.

## Files

- `physics_app.c` – the whole app
- `exports/` – your animation files are saved here
