# FH6 Free Look

Look around inside the car in Forza Horizon 6. Click the right stick (R3) in the driver's view, then use the stick: mirrors, blind spots, up, down, and over your shoulder out of the back. Click again and the stick does what it always did.

> **Status:** seen working in the game on build 6.498.592.0, in an Audi RS 6 Avant and a Ferrari F50. Later recordings also show it in an Audi RS 4 Avant, Audi RS 3 Sedan, BAC Mono and Aston Martin Valkyrie. 0.5.2 was used for a four-minute drive in the RS 3 and the Valkyrie. A nine-minute session involved four more cars, but free look use in each was not confirmed. In a stationary 0.5.3 test on this PC, a virtual Xbox controller toggled free look with R3 and the right stick turned the view; focus loss interrupted the end. 0.5.4 only changes when the add-on switches itself off after the game closed early. It has run in Forza on the same PC with a PS4 controller through DS4Windows: R3 turned free look on and the right stick worked. The new switch-off rule itself was only tested in a stand-in game.
>
> **Tested on one PC only. Not yet tested on a regular Steam or Microsoft Store install, or with the anti-cheat active.** If you try it there, please tell me how it goes.

![Looking back while driving](docs/looking-back.jpg)

*Audi RS 3 Sedan, looking back at 90 km/h. The rear seats come from [Real Mirrors](https://github.com/allusionsafk/fh6-real-mirrors). Colours: RenoDX.*

## Install

1. You need [ReShade](https://reshade.me) 6.9.1 or newer **with full add-on support**, installed for the game. If you use RenoDX, you already have it.
2. You need an Xbox controller, or one that Steam, DS4Windows or similar presents as one.
3. Put `FreeLook.addon64` in the game folder, next to `forzahorizon6.exe`.
4. Once, in the game: **Controls**, **Controller**, and remove Look Left, Look Right and Look Back from the right stick (X = Unbind). Keep them on the keyboard's arrow keys, where the game has them by default. Without this step the game jumps to its outside cameras when you look around.

It starts with the game. No other program and no window. To remove it, delete `FreeLook.addon64` (and `FreeLook.off` or `FreeLook.busy` if they are there) and put the three Look actions back.

If the game closes twice in a row while free look is getting started, it stays off from then on. That also happens if you quit twice in a row within about a minute of starting, or within half a minute of your first R3 click. (Up to 0.5.3, once was enough.) While it is off, the right stick does not look around unless you put the three Look actions back. Press Home, **Add-ons**, **FH6 Free Look**, **Try again** to give it another go.

## Use

| | Right stick |
|---|---|
| Free look off (start) | the game's own look left, right and back, with its outside cameras (the add-on presses the arrow keys for you) |
| Free look on | turns your head: up to 150 degrees to each side, 45 up, 40 down. Let go to face forward |

R3 switches between them, in the driver's views only. One short buzz means on, two mean off. If your horn is on R3, it will sound when you switch; move it if that bothers you.

To change how far, how fast or how smoothly it turns: press Home, open **Add-ons**, then **FH6 Free Look**.

## How it works

The game keeps one camera object, and the renderer asks it for the view through three small functions. The add-on gives that object its own copy of its function table, where those three return the game's view turned by your stick. The game still thinks you are in the driver's seat, so it draws the cabin and everything outside that comes into view.

It does not change the game's files or its program, on disk or in memory, and the tests check that byte for byte in a stand-in game. Only that one camera object is changed. If a game update changes the camera, the add-on stays off or keeps saying that it is looking for the camera, in its settings page and in `ReShade.log`.

When you look back, your head comes forward off the seat, or the headrest would fill the view. It does not lean sideways, so it stays inside the window. The amount was chosen with a separate calculation over the cabins of a quarter of the game's cars, which is not included here.

The game leaves out seats, rear doors or the rear wall in many cars' driver's view, because nobody could look back. [Real Mirrors](https://github.com/allusionsafk/fh6-real-mirrors) 0.4.2 and later switches them on. Without it you will see holes in some cars.

## Not known yet

- How it looks in other cars, and whether it works on a regular Steam or Microsoft Store install.
- Whether Windows Smart App Control lets it load. The file is not signed.
- In some menus the right stick may move the selection, because the add-on presses the arrow keys.
- Online, the world keeps moving behind the pause menu, so free look may keep the right stick there. Click R3 before opening a menu.

## Risk

It runs inside the game and changes what the camera returns. Forza's Code of Conduct forbids modifying the game, accounts have been banned, and the game has an [anti-cheat](https://forza.net/news/forza-horizon-6-anti-cheat-update). I can't tell you it is safe online. Use it offline and at your own risk.

## Build and test

`build.cmd` needs the free Visual Studio Build Tools. `test\build.cmd`, then `python test\run.py <path to ReShade's dxgi.dll>` runs the add-on in a stand-in game. The `pad` test also needs DS4Windows running, or `VIGEM_DLL` set to the path of its `Nefarius.ViGEm.Client.dll`.

## Credits

The [HorizonLens](https://github.com/DVS-code/HorizonLens-FH6) authors worked out how the game stores its camera and showed that a per-object function table is a clean way in. This add-on follows their method in its own code and would not exist without theirs, so it uses the same licence, GPL-3.0. [ReShade](https://github.com/crosire/reshade) by crosire and [Dear ImGui](https://github.com/ocornut/imgui) by Omar Cornut provide the headers in `src/include`, under their own licences.

Most of the code and text was written by Claude, an AI, and tested in the game by a person. Forza Horizon 6 © Microsoft Corporation. This is a fan project, not endorsed by or affiliated with Microsoft, Xbox, Turn 10 or Playground Games. Licence: GPL-3.0.
