# FH6 Free Look

Click the right stick (R3) in Forza Horizon 6 to switch between two ways of looking around:

| | Right stick does |
|---|---|
| **Free look off** (start) | the usual look left, look right, look behind |
| **Free look on** | moves your view smoothly in every direction, up and down included. Let go to face forward |

One short buzz means on, two mean off.

> **Status: experimental, not yet confirmed in the game.** The logic passes its own tests, but it has not been tried in a running game.

## How it works

Forza has a mouse free look: hold the right mouse button and move the mouse. This tool reads your controller and sends that mouse movement for you. With free look off it presses the game's own look keys (A, D and S by default). It sends input only while Forza is the front window. It does not open or change the game's files or memory, and installs no driver.

## Set up once in the game

Setting names are from the game's text; their place in the menus may differ.

1. **Advanced Controls > Mouse Free Look:** On.
2. **Controls > Remap your input device**, in a custom controller profile: check that steering, throttle, brake and gears are filled in. Then clear **Look Left, Look Right, Look Forward and Look Back** from the right stick, and move **Horn** off R3.
3. Leave the keyboard look keys at A, D, S and W.
4. Recommended: turn **Data Out** on, address `127.0.0.1`, port `5607`. The tool then knows when you are driving and leaves menus and the map alone.

To go back, choose your default controller layout again. While the look directions are cleared, the right stick only looks around when this tool is running.

## Use

Needs [PowerShell 7](https://learn.microsoft.com/powershell/scripting/install/installing-powershell-on-windows) and an Xbox-compatible controller.

```powershell
.\FreeLook.ps1
```

F8 stops it. It also stops by itself after Forza closes.

| Option | Default | Meaning |
|---|---|---|
| `-RangeX` | 1400 | how far a full push looks sideways, in mouse counts |
| `-RangeY` | 450 | how far a full push looks up or down |
| `-Deadzone` | 0.18 | how far the stick must move first |
| `-SmoothMs` | 90 | smoothing; lower is snappier |
| `-InvertY` | off | swap up and down |
| `-StartOn` | off | begin with free look on |
| `-NoBuzz` | off | no controller buzz |
| `-DataOutPort` | 5607 | must match the game; 0 turns this off |

The ranges are starting guesses. How far you can turn is up to the game, so looking straight out of the back may not be possible. `.\FreeLook.ps1 -SelfTest` runs the tests.

## Risk

This sends simulated mouse and keyboard input. Forza has not said whether tools like that are allowed, and accounts have been banned for other tools. I can't tell you this is safe online. Use it offline and at your own risk.

Written with AI assistance (Claude). Not affiliated with Microsoft, Xbox, Turn 10 or Playground Games. MIT licence.
