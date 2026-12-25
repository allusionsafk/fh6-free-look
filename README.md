# FH6 Free Look

Look around inside the car in Forza Horizon 6. Click the right stick (R3) in the driver's view, then use the stick: mirrors, blind spots, up, down, and over your shoulder out of the back. Click again and the stick does what it always did.

> **Status:** seen working in the game on build 6.498.592.0, in an Audi RS 6 Avant and a Ferrari F50. Later recordings also show it in an Audi RS 4 Avant, Audi RS 3 Sedan, BAC Mono and Aston Martin Valkyrie. 0.5.2 limits how fast your head turns (360 degrees a second), because faster turns smeared with DLSS and frame generation. That limit is not yet confirmed in the game. You can change it under "Fastest turn" in the add-on's settings.

## Install

1. You need [ReShade](https://reshade.me) 6.9.1 or newer **with full add-on support**, installed for the game. If you use RenoDX, you already have it.
2. Put `FreeLook.addon64` in the game folder, next to `forzahorizon6.exe`.

3. Once, in the game: **Controls**, **Controller**, and remove Look Left, Look Right and Look Back from the right stick (X = Unbind). Keep them on the keyboard's arrow keys, where the game has them by default. Without this step the game jumps to its outside cameras when you look around.

It starts with the game. No other program and no window. To remove it, delete the file and put the three Look actions back.

If the game ever closes while free look is starting, it stays off from then on. Press Home, **Add-ons**, **FH6 Free Look**, **Try again** to give it another go.

## Use

| | Right stick |
|---|---|
| Free look off (start) | the game's own look left, right and back, with its outside cameras (the add-on presses the arrow keys for you) |
| Free look on | turns your head: up to 150 degrees to each side, 45 up, 40 down. Let go to face forward |

R3 switches between them, in the driver's views only. One short buzz means on, two mean off. If your horn is on R3, it will sound when you switch; move it if that bothers you.

To change how far, how fast or how smoothly it turns: press Home, open **Add-ons**, then **FH6 Free Look**.

## How it works

The game keeps one camera object, and the renderer asks it for the view through three small functions. The add-on gives that object its own copy of its function table, where those three return the game's view turned by your stick. The game still thinks you are in the driver's seat, so it draws the cabin and everything outside that comes into view.

It does not change the game's files or its program, on disk or in memory, and the tests check that byte for byte. Only that one camera object is changed. If a game update changes the camera, the add-on stays off and says so in its settings page and in `ReShade.log`.

When you look back, your head comes forward off the seat, or the headrest would fill the view. It does not lean sideways, so it stays inside the window. The amount was chosen by tracing the path through the cabins of a quarter of the game's cars.

The game leaves out seats, rear doors or the rear wall in many cars' driver's view, because nobody could look back. [Real Mirrors](https://github.com/allusionsafk/fh6-real-mirrors) 0.4 and later switches them on. Without it you will see holes in some cars.

## Not known yet

- How it looks in other cars.
- Online, the world keeps moving behind the pause menu, so free look may keep the right stick there. Click R3 before opening a menu.

## Risk

It runs inside the game and changes what the camera returns. Forza's Code of Conduct forbids modifying the game, and accounts have been banned. I can't tell you it is safe online. Use it offline and at your own risk.

## Build and test

`build.cmd` needs the free Visual Studio Build Tools. `test\build.cmd`, then `python test\run.py <path to ReShade's dxgi.dll>` runs the add-on in a stand-in game. The `pad` test also needs DS4Windows.

## Credits

The [HorizonLens](https://github.com/DVS-code/HorizonLens-FH6) authors worked out how the game stores its camera and showed that a per-object function table is a clean way in. This add-on is separate code, but it would not exist without theirs. [ReShade](https://github.com/crosire/reshade) by crosire and [Dear ImGui](https://github.com/ocornut/imgui) by Omar Cornut provide the headers in `src/include`, under their own licences.

Written with AI assistance (Claude). Not affiliated with Microsoft, Xbox, Turn 10 or Playground Games. MIT licence.
