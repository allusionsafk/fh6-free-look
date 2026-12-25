# FH6 Free Look

Look around inside the car in Forza Horizon 6. Click the right stick (R3) in the driver's view, then use the stick: mirrors, blind spots, up, down, and over your shoulder out of the back. Click again and the stick does what it always did.

> **Status: not yet confirmed in the running game.** It passes its tests in a stand-in game with the real ReShade, and finds the camera in the program file of build 6.498.592.0.

## Install

1. You need [ReShade](https://reshade.me) 6.9.1 or newer **with full add-on support**, installed for the game. If you use RenoDX, you already have it.
2. Put `FreeLook.addon64` in the game folder, next to `forzahorizon6.exe`.

That is all. It starts with the game. No other program, no window, no game settings to change. To remove it, delete the file.

If you changed the game's controls for an older version of this mod, put Look Left, Look Right and Look Back on the right stick again.

## Use

| | Right stick |
|---|---|
| Free look off (start) | the game's own look left, right and back, with its outside cameras |
| Free look on | turns your head: up to 150 degrees to each side, 45 up, 40 down. Let go to face forward |

R3 switches between them, in the driver's views only. One short buzz means on, two mean off. While you are in a driver's view the game does not see R3, so the horn will not sound if yours is on R3.

To change how far, how fast or how smoothly it turns: press Home, open **Add-ons**, then **FH6 Free Look**.

## How it works

The game keeps one camera object, and the renderer asks it for the view through three small functions. The add-on gives that object its own copy of its function table, where those three return the game's view turned by your stick. The game still thinks you are in the driver's seat, so it draws the cabin and everything outside that comes into view. While you look around, the add-on tells the game the right stick is at rest, so it does not jump to its outside cameras.

It does not change the game's files or its program code. If a game update changes the camera, the add-on stays off and says so in its settings page and in `ReShade.log`.

When you look back, your head leans sideways and forward, as it would in a real car. Otherwise the headrest fills the view. The amount was chosen by tracing the path through the cabins of 45 cars: in 4 to 7% of cases the head still brushes the seat or trim.

## Not known yet

- How it looks in the running game, and whether some cabins have parts missing behind the seats.
- Online, the world keeps moving behind the pause menu, so free look may keep the right stick there. Click R3 before opening a menu.

## Risk

It runs inside the game and changes what the camera returns. Forza's Code of Conduct forbids modifying the game, and accounts have been banned. I can't tell you it is safe online. Use it offline and at your own risk.

## Build and test

`build.cmd` needs the free Visual Studio Build Tools. `test\build.cmd`, then `python test\run.py <path to ReShade's dxgi.dll>` runs the add-on in a stand-in game. The `pad` test also needs DS4Windows.

## Credits

The [HorizonLens](https://github.com/DVS-code/HorizonLens-FH6) authors worked out how the game stores its camera and showed that a per-object function table is a clean way in. This add-on is separate code, but it would not exist without theirs. [ReShade](https://github.com/crosire/reshade) by crosire and [Dear ImGui](https://github.com/ocornut/imgui) by Omar Cornut provide the headers in `src/include`, under their own licences.

Written with AI assistance (Claude). Not affiliated with Microsoft, Xbox, Turn 10 or Playground Games. MIT licence.
