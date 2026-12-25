<#
FH6 Free Look. Most people only need to double-click Start.cmd. Works in the PowerShell that Windows includes.

Click the right stick (R3) to switch between two ways of looking around in Forza Horizon 6.

  Free look OFF (start)  stick left / right / back = the game's own look left, look right, look behind
  Free look ON           the stick moves your view smoothly in every direction, up and down included; let go to face forward

It reads the controller with Windows' own XInput and sends ordinary keyboard and mouse input, only while Forza is the front window.
It does not open, read or change the game's files or memory. One short buzz = on, two = off. F8 stops it.

Set up once in the game: Mouse Free Look On, and clear the four Look directions from the right stick. README has the rest.
#>
param([int]$RangeX = 1400, [int]$RangeY = 450, [double]$Deadzone = 0.18, [double]$Curve = 1.5, [int]$SmoothMs = 90, [switch]$InvertY, [switch]$StartOn, [switch]$NoBuzz, [int]$DataOutPort = 5607, [switch]$SelfTest, [switch]$Friendly) # Friendly = started by double-click
$ErrorActionPreference = 'Stop'
Add-Type -TypeDefinition @'
using System; using System.Runtime.InteropServices; using System.Threading; using System.Diagnostics; using System.Net; using System.Net.Sockets;
public class LookMapper { // stick position -> mouse movement; the view follows the stick and returns exactly to centre
    public double RangeX, RangeY, Dead, Curve, Tau; double px, py; long sx, sy; public bool Active;
    public void Step(double x, double y, double dt, out int dx, out int dy) {
        double r = Math.Sqrt(x * x + y * y), tx = 0, ty = 0;
        if (r > Dead) { double k = Math.Pow(Math.Min(1, (r - Dead) / (1 - Dead)), Curve) / r; tx = x * k * RangeX; ty = y * k * RangeY; }
        double a = Tau <= 0 ? 1 : 1 - Math.Exp(-dt / Tau); px += (tx - px) * a; py += (ty - py) * a;
        bool rest = r <= Dead && Math.Abs(px) < 1 && Math.Abs(py) < 1; if (rest) { px = 0; py = 0; }
        long nx = (long)Math.Round(px), ny = (long)Math.Round(py); dx = (int)(nx - sx); dy = (int)(ny - sy); sx = nx; sy = ny; Active = !rest;
    }
    public void Reset() { px = py = 0; sx = sy = 0; Active = false; }
}
public class Glance { // stick position -> one look key, or none. Easier to hold (0.35) than to start (0.55), so it does not flicker.
    public const ushort Forward = 0x11, Left = 0x1E, Back = 0x1F, Right = 0x20; public ushort Key;
    public ushort Step(double x, double yUp) {
        double r = Math.Sqrt(x * x + yUp * yUp); if (r < (Key == 0 ? 0.55 : 0.35)) return Key = 0;
        double ax = Math.Abs(x), ay = Math.Abs(yUp); bool side = ax > ay * ((Key == Left || Key == Right) ? 0.8 : 1.25) || (Key == 0 && ax >= ay);
        return Key = side ? (x < 0 ? Left : Right) : (yUp < 0 ? Back : (ushort)0); // pushing up means "face forward", which is where you already look
    }
}
public class Toggle { bool was; public bool On; public bool Step(bool pressed) { bool hit = pressed && !was; was = pressed; if (hit) On = !On; return hit; } public void Forget(bool pressed) { was = pressed; } }
public class DriveGate { // Forza's own "Data Out". Until a first packet arrives we cannot know, so we do not block.
    public bool Seen; bool racing; double at = -9; public void Packet(byte[] d, int n, double t) { if (n < 4) return; Seen = true; at = t; racing = BitConverter.ToInt32(d, 0) == 1; }
    public bool Driving(double t) { return !Seen || (racing && t - at < 0.5); }
}
public static class FreeLook {
    [StructLayout(LayoutKind.Sequential)] struct Pad { public ushort B; public byte LT, RT; public short LX, LY, RX, RY; }
    [StructLayout(LayoutKind.Sequential)] struct State { public uint N; public Pad P; }
    [StructLayout(LayoutKind.Sequential)] struct Vib { public ushort L, R; }
    [StructLayout(LayoutKind.Sequential)] struct Mi { public int dx, dy; public uint data, flags, time; public IntPtr extra; }
    [StructLayout(LayoutKind.Sequential)] struct Ki { public ushort vk, scan; public uint flags, time; public IntPtr extra; }
    [StructLayout(LayoutKind.Explicit)] struct U { [FieldOffset(0)] public Mi mi; [FieldOffset(0)] public Ki ki; }
    [StructLayout(LayoutKind.Sequential)] struct In { public uint type; public U u; }
    [DllImport("xinput1_4.dll")] static extern uint XInputGetState(uint i, out State s);
    [DllImport("xinput1_4.dll")] static extern uint XInputSetState(uint i, ref Vib v);
    [DllImport("user32.dll")] static extern uint SendInput(uint n, In[] i, int size);
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll")] static extern short GetAsyncKeyState(int k);
    static void Mouse(uint f, int x, int y) { var i = new In[1]; i[0].u.mi.dx = x; i[0].u.mi.dy = y; i[0].u.mi.flags = f; SendInput(1, i, Marshal.SizeOf(typeof(In))); }
    static void Key(ushort scan, bool up) { var i = new In[1]; i[0].type = 1; i[0].u.ki.scan = scan; i[0].u.ki.flags = 8u | (up ? 2u : 0u); SendInput(1, i, Marshal.SizeOf(typeof(In))); }
    public static int InputSize() { return Marshal.SizeOf(typeof(In)); }
    public static int FindPad() { State s; for (uint i = 0; i < 4; i++) if (XInputGetState(i, out s) == 0) return (int)i; return -1; }
    static uint lastPid; static bool lastIs;
    static bool Front() {
        uint pid; GetWindowThreadProcessId(GetForegroundWindow(), out pid);
        if (pid != lastPid) { lastPid = pid; try { using (var p = Process.GetProcessById((int)pid)) lastIs = p.ProcessName.Equals("forzahorizon6", StringComparison.OrdinalIgnoreCase); } catch { lastIs = false; } }
        return lastIs;
    }
    static bool Running() { var a = Process.GetProcessesByName("forzahorizon6"); foreach (var p in a) p.Dispose(); return a.Length > 0; }
    static void Buzz(uint pad, int times) { ThreadPool.QueueUserWorkItem(_ => { for (int k = 0; k < times; k++) { var v = new Vib { L = 26000, R = 26000 }; XInputSetState(pad, ref v); Thread.Sleep(110); v = new Vib(); XInputSetState(pad, ref v); Thread.Sleep(90); } }); }
    public static string Run(LookMapper m, Toggle tog, bool invertY, bool buzz, int port) {
        bool rmb = false, seenGame = false, toldPad = false, toldData = false; ushort held = 0; int pad = -1; var w = Stopwatch.StartNew(); double last = 0, scan = -9, alive = -9; var gl = new Glance(); var gate = new DriveGate(); Socket udp = null; var buf = new byte[2048];
        if (port > 0) try { udp = new Socket(AddressFamily.InterNetwork, SocketType.Dgram, ProtocolType.Udp) { Blocking = false }; udp.Bind(new IPEndPoint(IPAddress.Loopback, port)); } catch (SocketException) { if (udp != null) udp.Dispose(); udp = null; Console.WriteLine("Data Out port " + port + " is used by another program; menus will not be detected."); }
        Action letGo = () => { if (rmb) { Mouse(0x10, 0, 0); rmb = false; } if (held != 0) { Key(held, true); held = 0; } gl.Key = 0; m.Reset(); };
        try {
            while ((GetAsyncKeyState(0x77) & 0x8000) == 0) {
                Thread.Sleep(4); double t = w.Elapsed.TotalSeconds, dt = Math.Min(0.05, t - last); last = t;
                if (t - alive > 3) { alive = t; bool r = Running(); if (r) { if (!seenGame) Console.WriteLine("Forza is running."); seenGame = true; } else if (seenGame) return "Forza closed, so free look stopped too."; }
                if (pad < 0 && t - scan > 2) { scan = t; pad = FindPad(); if (pad >= 0) { Console.WriteLine("Controller found."); toldPad = false; } else if (!toldPad) { Console.WriteLine("No controller yet. Turn it on or plug it in; it will be picked up by itself."); toldPad = true; } }
                State s = new State(); if (pad >= 0 && XInputGetState((uint)pad, out s) != 0) { pad = -1; s = new State(); }
                if (udp != null) try { while (udp.Available > 0) gate.Packet(buf, udp.Receive(buf), t); } catch (SocketException) { }
                bool r3 = (s.P.B & 0x80) != 0;
                if (gate.Seen && !toldData) { toldData = true; Console.WriteLine("Data Out is on: menus and the map will be left alone."); }
                if (!Front() || !gate.Driving(t)) { letGo(); tog.Forget(r3); continue; }
                if (tog.Step(r3)) { letGo(); Console.WriteLine(tog.On ? "Free look ON" : "Free look OFF"); if (buzz && pad >= 0) Buzz((uint)pad, tog.On ? 1 : 2); }
                double x = s.P.RX / 32767.0, y = s.P.RY / 32767.0;
                if (tog.On) {
                    int dx, dy; m.Step(x, (invertY ? 1 : -1) * y, dt, out dx, out dy);
                    if (m.Active && !rmb) { Mouse(0x08, 0, 0); rmb = true; } if (dx != 0 || dy != 0) Mouse(0x01, dx, dy); if (rmb && !m.Active) { Mouse(0x10, 0, 0); rmb = false; }
                } else { ushort k = gl.Step(x, y); if (k != held) { if (held != 0) Key(held, true); if (k != 0) Key(k, false); held = k; } }
            }
            return "Stopped with F8.";
        } finally { letGo(); if (udp != null) udp.Dispose(); }
    }
}
'@
$m = [LookMapper]::new(); $m.RangeX = $RangeX; $m.RangeY = $RangeY; $m.Dead = $Deadzone; $m.Curve = $Curve; $m.Tau = $SmoothMs / 1000
if ($SelfTest) {
    $run = { param($x, $y, $n) $a = 0; $b = 0; $dx = 0; $dy = 0; for ($i = 0; $i -lt $n; $i++) { $m.Step($x, $y, 0.004, [ref]$dx, [ref]$dy); $a += $dx; $b += $dy }; $a, $b }
    $ok = { param($name, $c) if (-not $c) { throw "FAILED: $name" }; "ok: $name" }
    $r = & $run 0.1 0.1 500; & $ok 'a resting stick does not move the view' ($r[0] -eq 0 -and $r[1] -eq 0 -and -not $m.Active)
    $r = & $run 1 0 500; & $ok 'full right looks exactly RangeX' ([math]::Abs($r[0] - $RangeX) -le 1 -and $r[1] -eq 0)
    $r = & $run 0 0 500; & $ok 'letting go returns exactly to centre' ([math]::Abs($r[0] + $RangeX) -le 1 -and -not $m.Active)
    $r = & $run 0 -1 500; & $ok 'up and down work' ([math]::Abs($r[1] + $RangeY) -le 1); $null = & $run 0 0 500
    $r = & $run 0.707 0.707 500; & $ok 'diagonals move both ways' ($r[0] -gt 0.65 * $RangeX -and $r[1] -gt 0.65 * $RangeY)
    $g = [Glance]::new(); & $ok 'glance: left, right, back, and nothing for a small push' ($g.Step(-0.9, 0) -eq [Glance]::Left -and $g.Step(0, 0) -eq 0 -and $g.Step(0.9, 0) -eq [Glance]::Right -and $g.Step(0, 0) -eq 0 -and $g.Step(0, -0.9) -eq [Glance]::Back -and $g.Step(0, 0) -eq 0 -and $g.Step(0.4, 0) -eq 0)
    & $ok 'glance: pushing up sends nothing' ($g.Step(0, 0.9) -eq 0); $null = $g.Step(0, 0); $null = $g.Step(-0.9, 0)
    & $ok 'glance: a held look survives a wobble and ends on release' ($g.Step(-0.4, 0.1) -eq [Glance]::Left -and $g.Step(-0.2, 0) -eq 0)
    $t = [Toggle]::new(); $a = $t.Step($true); $b = $t.Step($true); $c = $t.On; $null = $t.Step($false); $null = $t.Step($true); & $ok 'R3 switches once per click, not while held' ($a -and -not $b -and $c -and -not $t.On)
    $t = [Toggle]::new(); $t.Forget($true); & $ok 'an R3 click made in a menu does not switch' (-not $t.Step($true) -and -not $t.On)
    $d = [DriveGate]::new(); $x = $d.Driving(1); $d.Packet([byte[]](1, 0, 0, 0), 4, 2); $y = $d.Driving(2.1); $z = $d.Driving(3); $d.Packet([byte[]](0, 0, 0, 0), 4, 4); & $ok 'Data Out: acts when driving, not in menus or when packets stop' ($x -and $y -and -not $z -and -not $d.Driving(4.1))
    & $ok 'a full circle of the stick reaches every glance and lets go' $($s = @{}; $g = [Glance]::new(); 0..359 | ForEach-Object { $s[[int]$g.Step([math]::Cos($_ * [math]::PI / 180), [math]::Sin($_ * [math]::PI / 180))] = 1 }; $null = $g.Step(0, 0); $s.Count -eq 4 -and $g.Key -eq 0)
    & $ok 'input structure is the size Windows expects' ([FreeLook]::InputSize() -eq 40)
    "Controller found: $([FreeLook]::FindPad())  (-1 = none connected right now)"; return
}
$t = [Toggle]::new(); $t.On = [bool]$StartOn
# only one copy at a time: two would both answer the stick
$first = $false; $one = New-Object Threading.Mutex($true, 'Local\FH6FreeLook', [ref]$first); if (-not $first) { 'Free look is already running in another window.'; $one.Dispose(); return }
if ($Friendly) {
@"
ONCE, in the game's settings:
  1. Advanced Controls: turn Mouse Free Look on.
  2. Controls > Controller: highlight Look Left and press X (Unbind).
     Do the same for Look Right, Look Back and Look Forward, then save.
  Optional: move Horn off R3 (otherwise it honks when you switch).
  Optional: turn Data Out on, address 127.0.0.1, port $DataOutPort, so the
  stick does not also move menus and the map.

"@
}
"Ready. Leave this window open and play. While driving, click the right stick (R3):"
"  one buzz = free look on, two buzzes = normal views. F8 stops it. It also stops when Forza closes."
try { [FreeLook]::Run($m, $t, [bool]$InvertY, (-not $NoBuzz), $DataOutPort) } finally { $one.ReleaseMutex(); $one.Dispose() }
