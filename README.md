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

## Use

1. Download the zip and unzip it.
2. Double-click **Start**. Windows may ask whether to run it, because it came from the internet.
3. Leave the window open and play. While driving, click R3.

It stops when Forza closes, or when you press F8. Nothing is installed, so removing it means deleting the folder.

## Set up once in the game

1. **Advanced Controls:** turn **Mouse Free Look** on.
2. **Controls > Controller:** highlight **Look Left** and press **X (Unbind)**. Do the same for **Look Right**, **Look Back** and **Look Forward**, then save with the Menu button.

Optional:

- Move **Horn** off R3. Otherwise it honks when you switch.
- Turn **Data Out** on, address `127.0.0.1`, port `5607`. The tool then knows when you are driving, so the stick doesn't also move menus and the map.

Leave the keyboard look keys at A, D, S and W. While the look directions are unbound, the right stick only looks around when this tool is running. To go back, choose your default controller layout again.

## Settings

Run it from PowerShell to change these, for example `.\FreeLook.ps1 -RangeX 1800`. You need an Xbox-compatible controller.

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
