# FH6 Free Look

Click the right stick (R3) in Forza Horizon 6 to switch between two ways of looking around:

| | Right stick does |
|---|---|
| **Free look off** (start) | the usual look left, look right, look behind |
| **Free look on** | moves your view smoothly inside the car, up and down included. Let go to face forward |

One short buzz means on, two mean off.

> **Status: experimental, not yet confirmed in the game.** An earlier version did not work: it pressed the wrong look keys and could push the view out of the car. This version fixes both and was checked against recordings of the game, not yet in the game itself.

## How it works

Forza has a mouse free look: hold the right mouse button and move the mouse. This tool reads your controller and sends that mouse movement for you. With free look off it presses the game's own look keys (the left, right and down arrow keys by default). It sends input only while Forza is the front window. It does not open or change the game's files or memory, and installs no driver.

### Staying inside the car

Forza cuts to an outside camera when you look too far round. A player of another tool put that at about 85 degrees to each side. The tool finds the limit by itself: on your first full push it reaches a little further each moment, notices when the car's dark roof disappears from the picture, comes back in and remembers the limit for that side in `look-limit.txt`. To do this it looks at a tiny copy (160 x 100) of the Forza window. Nothing is saved or sent.

This needs daylight and a car with a roof. Otherwise it changes nothing. It cannot show you the rear window from inside, because the game leaves the car before that.

If the view does not turn at all, or the outside cameras still appear, the tool buzzes four times and says in its window which game setting is probably wrong.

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

Leave the keyboard look keys on the arrow keys. While the look directions are unbound, the right stick only looks around when this tool is running. To go back, choose your default controller layout again.

## Settings

Run it from PowerShell to change these, for example `.\FreeLook.ps1 -RangeX 1800`. You need an Xbox-compatible controller.

| Option | Default | Meaning |
|---|---|---|
| `-RangeX` | found by itself | how far a full push looks sideways, in mouse counts. Setting it turns the search off |
| `-Relearn` | off | forget the saved limits and search again |
| `-NoWatch` | off | never look at the picture; use a fixed range |
| `-LookKeys` | `Left,Right,Down` | the game's keys for look left, right and back |
| `-RangeY` | 450 | how far a full push looks up or down |
| `-Deadzone` | 0.18 | how far the stick must move first |
| `-SmoothMs` | 90 | smoothing; lower is snappier |
| `-InvertY` | off | swap up and down |
| `-StartOn` | off | begin with free look on |
| `-NoBuzz` | off | no controller buzz |
| `-DataOutPort` | 5607 | must match the game; 0 turns this off |

`.\FreeLook.ps1 -SelfTest` runs the tests.

## Risk

This sends simulated mouse and keyboard input. Forza has not said whether tools like that are allowed, and accounts have been banned for other tools. I can't tell you this is safe online. Use it offline and at your own risk.

Written with AI assistance (Claude). Not affiliated with Microsoft, Xbox, Turn 10 or Playground Games. MIT licence.
