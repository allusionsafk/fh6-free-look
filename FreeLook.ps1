<#
FH6 Free Look. Most people only need to double-click Start.cmd. Works in the PowerShell that Windows includes.

Click the right stick (R3) to switch between two ways of looking around in Forza Horizon 6.

  Free look OFF (start)  stick left / right / back = the game's own look left, look right, look behind
  Free look ON           the stick moves your view smoothly inside the car, up and down included; let go to face forward

Forza leaves the car when you look too far round. The tool finds that edge by itself: on your first full push it goes a little
further each moment, notices when the car's dark roof disappears from the picture, comes back in, and remembers the limit.

It reads the controller with Windows' own XInput and sends ordinary keyboard and mouse input, only while Forza is the front window.
To find the edge it looks at a tiny copy (160 x 100) of the Forza window; nothing is saved or sent. It does not open, read or
change the game's files or memory. One short buzz = on, two = off. F8 stops it.

Set up once in the game: Mouse Free Look On, and clear the four Look directions from the right stick. README has the rest.
#>
param([int]$RangeX = 0, [int]$RangeY = 450, [double]$Deadzone = 0.18, [double]$Curve = 1.5, [int]$SmoothMs = 90, [switch]$InvertY, [switch]$StartOn, [switch]$NoBuzz, [int]$DataOutPort = 5607, [string]$LookKeys = 'Left,Right,Down', [switch]$Relearn, [switch]$NoWatch, [switch]$SelfTest, [switch]$Friendly) # Friendly = started by double-click
$ErrorActionPreference = 'Stop'
Add-Type -TypeDefinition @'
using System; using System.Runtime.InteropServices; using System.Threading; using System.Diagnostics; using System.Net; using System.Net.Sockets;
public class LookMapper { // stick position -> mouse movement; the view follows the stick and returns exactly to centre
    public double RangeX, RangeY, Dead, Curve, Tau; double px, py; long sx, sy; public bool Active; public double AtX { get { return sx; } } public double AtY { get { return sy; } }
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
    public const ushort Left = 1, Right = 2, Back = 3; public ushort Key; // a direction; which keyboard key it presses is set in Run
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
public class Edge { // how far the view may turn before Forza leaves the car, learned from the picture
    public double Y, Floor = 300, Max = 20000; public double[] Side; bool[] learned = new bool[2], sure = new bool[2]; int d = 1; // each side has its own limit: 0 = left, 1 = right
    public double X { get { return Side[d]; } set { Side[d] = value; } } public bool Learned { get { return learned[d]; } set { learned[d] = value; } } public bool Sure { get { return sure[d]; } set { sure[d] = value; if (value) News = true; } }
    public bool AllLearned { get { return learned[0] && learned[1]; } } public void Load(double l, double r, double y) { Side[0] = l; Side[1] = r; Y = y; for (int i = 0; i < 2; i++) learned[i] = sure[i] = Side[i] != x0; }
    public bool News, Armed, Fixed; bool sureY = true; readonly double x0, y0; double inX, inY; // Sure = seen from inside at the new limit, so it is worth keeping
    public string Say; // Say = something to tell the player, once
    double outSince = -1, inAt = -9, look0 = -1, markX; bool[] rest, mark; int outs; double pulled = -9; bool toldStill, toldStick, turned;
    public Edge(double x, double y) { x0 = x; Side = new[] { x, x }; Y = y0 = y; }
    public static void Measure(byte[] g, out double roof, out double all) { int r = 0, a = 0; for (int y = 0; y < 100; y++) for (int x = 0; x < 160; x++) if (g[y * 160 + x] < 40) { a++; if (y >= 2 && y < 10 && x >= 8 && x < 140) r++; } roof = r / 1056.0; all = a / 16000.0; }
    static bool[] Mask(byte[] g) { var m = new bool[16000]; for (int i = 0; i < 16000; i++) m[i] = g[i] < 40; return m; }
    static double Same(bool[] a, bool[] b, int shift) { int i = 0, u = 0; for (int y = 0; y < 100; y++) for (int x = Math.Max(0, shift); x < 160 + Math.Min(0, shift); x++) { bool p = a[y * 160 + x], q = b[y * 160 + x - shift]; if (p && q) i++; if (p || q) u++; } return u == 0 ? 1 : (double)i / u; }
    // has the car's dark outline slid sideways between two pictures? 1 = yes, -1 = no, 0 = cannot tell. Hands on the wheel and changing light do not count as turning.
    public static int Turned(bool[] a, bool[] b) { double s0 = Same(a, b, 0), best = s0; int at = 0; for (int k = 1; k <= 40; k++) for (int d = -k; d <= k; d += 2 * k) { double v = Same(a, b, d); if (v > best + 0.002) { best = v; at = k; } } return at >= 4 || s0 < 0.55 ? 1 : at <= 1 && s0 > 0.75 ? -1 : 0; }
    // one picture. cx, cy = how far we have turned (mouse counts), resting = stick let go and view back at the front
    public void See(byte[] g, double t, double cx, double cy, bool resting) {
        double roof, all; Measure(g, out roof, out all); bool inside = roof > 0.4, outside = roof < 0.2 && all < 0.2; double ax = Math.Abs(cx), ay = Math.Abs(cy);
        if (resting) { look0 = -1; outs = 0; outSince = -1; inX = inY = 0; Armed = inside && all < 0.8; rest = Armed ? Mask(g) : null; mark = null; turned = false; return; } // at night or without a roof there is nothing to go by, so nothing is learned
        if (!Armed) return; if (look0 < 0) look0 = t; int side0 = cx < 0 ? 0 : 1; if (side0 != d) { d = side0; mark = null; inX = 0; outs = 0; }
        if (inside) { inAt = t; outs = 0; outSince = -1; inX = ax; inY = ay; if (Learned && !Sure && !Fixed && t - pulled > 0.5 && ax > 0.9 * X) Sure = true; if (!sureY && t - pulled > 0.5 && ay > 0.9 * Y) { sureY = true; News = true; } } else if (outside) { outs++; if (outSince < 0) outSince = t; }
        if (outs >= 2 && t - pulled > 0.5) { // twice in a row, and not merely the last correction still on its way
            pulled = t; outs = 0; bool side = ax / X >= ay / Y; if (side) { Learned = true; Sure = false; } else sureY = false; double now = side ? X : Y, to = Math.Max(side ? Floor : Floor / 3, 0.85 * Math.Min(now, side ? (ax + inX) / 2 : (ay + inY) / 2)); // the edge lies between the last picture from inside and this one
            if (to >= now * 0.999) { if (!toldStick) { toldStick = true; Say = "Forza still shows the outside cameras. Look Left / Right / Back / Forward are probably still set to the right stick: Controls > Controller, X = Unbind, then save."; } learned = new bool[2]; sure = new bool[2]; Side = new[] { x0, x0 }; Y = y0; sureY = true; News = false; } else if (side) X = to; else Y = to; return;
        }
        if (inside && !turned && ax > 500) {
            int k = Turned(rest, Mask(g)); if (k > 0) { turned = true; Fixed = false; }
            else if (k < 0 && ax > 1000 && t - look0 > 1.5 && !toldStill) { toldStill = true; Fixed = true; Say = "The view is not turning. In Forza open Advanced Controls and turn Mouse Free Look on. Also check that you are in the driver's view."; }
        }
    }
    // full push, still inside: allow a little more. Stops when the picture stops changing, because then Forza itself has stopped turning.
    public void Grow(byte[] g, double t, double dt, double cx) {
        if (Learned || Fixed || !Armed || !turned || t - inAt > 0.2 || Math.Abs(cx) < 0.95 * X) { return; }
        if (mark == null) { mark = Mask(g); markX = X; } else if (X > markX * 1.4) { var m = Mask(g); if (Turned(mark, m) < 0) { X = markX; Learned = true; return; } mark = m; markX = X; }
        X = Math.Min(Max, X * (1 + 0.35 * Math.Min(dt, 0.1))); if (X >= Max) Learned = true;
    }
}
public static class Eye { // a tiny grey copy of the front window's picture
    [StructLayout(LayoutKind.Sequential)] struct Rc { public int L, T, R, B; } [StructLayout(LayoutKind.Sequential)] struct Pt { public int X, Y; }
    [StructLayout(LayoutKind.Sequential)] struct Bi { public int size, w, h; public short planes, bits; public int comp, img, xp, yp, used, imp, c; }
    [DllImport("user32.dll")] static extern bool GetClientRect(IntPtr h, out Rc r); [DllImport("user32.dll")] static extern bool ClientToScreen(IntPtr h, ref Pt p); [DllImport("user32.dll")] static extern IntPtr GetDC(IntPtr h); [DllImport("user32.dll")] static extern int ReleaseDC(IntPtr h, IntPtr d); [DllImport("user32.dll")] static extern IntPtr SetThreadDpiAwarenessContext(IntPtr c);
    [DllImport("gdi32.dll")] static extern IntPtr CreateCompatibleDC(IntPtr d); [DllImport("gdi32.dll")] static extern IntPtr CreateDIBSection(IntPtr d, ref Bi b, uint u, out IntPtr bits, IntPtr s, uint o); [DllImport("gdi32.dll")] static extern IntPtr SelectObject(IntPtr d, IntPtr o); [DllImport("gdi32.dll")] static extern bool DeleteObject(IntPtr o); [DllImport("gdi32.dll")] static extern bool DeleteDC(IntPtr d); [DllImport("gdi32.dll")] static extern bool StretchBlt(IntPtr a, int x, int y, int w, int h, IntPtr b, int sx, int sy, int sw, int sh, uint rop);
    [ThreadStatic] static bool aware;
    public static byte[] Grab(IntPtr win) {
        if (!aware) { try { SetThreadDpiAwarenessContext(new IntPtr(-4)); } catch (EntryPointNotFoundException) { } aware = true; }
        Rc r; var p = new Pt(); if (!GetClientRect(win, out r) || r.R < 320 || r.B < 200 || !ClientToScreen(win, ref p)) return null;
        IntPtr scr = GetDC(IntPtr.Zero), mem = CreateCompatibleDC(scr), bits, bmp, old; var bi = new Bi { size = 40, w = 160, h = -100, planes = 1, bits = 32 }; bmp = CreateDIBSection(mem, ref bi, 0, out bits, IntPtr.Zero, 0); old = SelectObject(mem, bmp);
        try { if (!StretchBlt(mem, 0, 0, 160, 100, scr, p.X, p.Y, r.R, r.B, 0x00CC0020)) return null; var c = new byte[64000]; Marshal.Copy(bits, c, 0, 64000); var g = new byte[16000]; for (int i = 0; i < 16000; i++) g[i] = (byte)((c[4 * i] * 29 + c[4 * i + 1] * 150 + c[4 * i + 2] * 77) >> 8); return g; }
        finally { SelectObject(mem, old); DeleteObject(bmp); DeleteDC(mem); ReleaseDC(IntPtr.Zero, scr); }
    }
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
    static void Key(ushort scan, bool up) { var i = new In[1]; i[0].type = 1; i[0].u.ki.scan = (ushort)(scan & 0xff); i[0].u.ki.flags = 8u | (up ? 2u : 0u) | (scan > 0xff ? 1u : 0u); // arrow keys need the "extended" mark
        SendInput(1, i, Marshal.SizeOf(typeof(In))); }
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
    static volatile bool watching, looking, quit; static double sawX, sawY; static readonly object gate0 = new object();
    // looks at the picture on its own thread so that the stick never waits for it
    static void Watcher(Edge e, Stopwatch w) {
        double last = 0, restAt = 0; bool settled = false; while (!quit) {
            bool l = looking; Thread.Sleep(!l ? 250 : settled ? 250 : 40); if (!watching || !Front()) { last = 0; continue; }
            try { double t0 = w.Elapsed.TotalSeconds; double x, y; lock (gate0) { x = sawX; y = sawY; } bool rest = x == 0 && y == 0; if (!rest) restAt = t0; if (rest && t0 - restAt < 0.6) continue; // give the view time to swing back first
                var g = Eye.Grab(GetForegroundWindow()); double t = w.Elapsed.TotalSeconds; if (g == null) continue; lock (e) { e.See(g, t, x, y, rest); if (!rest) e.Grow(g, t, last > 0 ? t - last : 0, x); } settled = !rest && e.Sure; last = t; } // often while searching, now and then once the limit is known
            catch (Exception ex) { Console.WriteLine("Could not look at the picture, so the look limit stays as it is: " + ex.Message); return; }
        }
    }
    public static string Run(LookMapper m, Toggle tog, bool invertY, bool buzz, int port, Edge edge, bool watch, ushort[] keys, Action<double, double, double> save) {
        bool rmb = false, seenGame = false, toldPad = false, toldData = false; ushort held = 0; int pad = -1; var w = Stopwatch.StartNew(); double last = 0, scan = -9, alive = -9; var gl = new Glance(); var gate = new DriveGate(); Socket udp = null; var buf = new byte[2048];
        if (port > 0) try { udp = new Socket(AddressFamily.InterNetwork, SocketType.Dgram, ProtocolType.Udp) { Blocking = false }; udp.Bind(new IPEndPoint(IPAddress.Loopback, port)); } catch (SocketException) { if (udp != null) udp.Dispose(); udp = null; Console.WriteLine("Data Out port " + port + " is used by another program; menus will not be detected."); }
        quit = false; watching = false; looking = false; if (watch) new Thread(() => Watcher(edge, w)) { IsBackground = true, Priority = ThreadPriority.BelowNormal }.Start();
        Action letGo = () => { looking = false; lock (gate0) { sawX = sawY = 0; } if (rmb) { Mouse(0x10, 0, 0); rmb = false; } if (held != 0) { Key(held, true); held = 0; } gl.Key = 0; m.Reset(); };
        try {
            while ((GetAsyncKeyState(0x77) & 0x8000) == 0) {
                Thread.Sleep(4); double t = w.Elapsed.TotalSeconds, dt = Math.Min(0.05, t - last); last = t;
                if (t - alive > 3) { alive = t; bool r = Running(); if (r) { if (!seenGame) Console.WriteLine("Forza is running."); seenGame = true; } else if (seenGame) return "Forza closed, so free look stopped too."; }
                if (pad < 0 && t - scan > 2) { scan = t; pad = FindPad(); if (pad >= 0) { Console.WriteLine("Controller found."); toldPad = false; } else if (!toldPad) { Console.WriteLine("No controller yet. Turn it on or plug it in; it will be picked up by itself."); toldPad = true; } }
                State s = new State(); if (pad >= 0 && XInputGetState((uint)pad, out s) != 0) { pad = -1; s = new State(); }
                if (udp != null) try { while (udp.Available > 0) gate.Packet(buf, udp.Receive(buf), t); } catch (SocketException) { }
                bool r3 = (s.P.B & 0x80) != 0;
                if (gate.Seen && !toldData) { toldData = true; Console.WriteLine("Data Out is on: menus and the map will be left alone."); }
                if (!Front() || !gate.Driving(t)) { watching = false; letGo(); tog.Forget(r3); continue; }
                if (tog.Step(r3)) { letGo(); Console.WriteLine(tog.On ? "Free look ON" : "Free look OFF"); if (buzz && pad >= 0) Buzz((uint)pad, tog.On ? 1 : 2); }
                double x = s.P.RX / 32767.0, y = s.P.RY / 32767.0;
                watching = watch && tog.On;
                if (tog.On) {
                    string say; lock (edge) { m.RangeX = edge.Side[x < 0 ? 0 : 1]; m.RangeY = edge.Y; say = edge.Say; edge.Say = null; if (edge.News) { edge.News = false; save(edge.Side[0], edge.Side[1], edge.Y); Console.WriteLine("Found the edge of the inside view and saved it."); } }
                    if (say != null) { Console.WriteLine(say); if (buzz && pad >= 0) Buzz((uint)pad, 4); }
                    int dx, dy; m.Step(x, (invertY ? 1 : -1) * y, dt, out dx, out dy);
                    if (m.Active && !rmb) { Mouse(0x08, 0, 0); rmb = true; } if (dx != 0 || dy != 0) Mouse(0x01, dx, dy); if (rmb && !m.Active) { Mouse(0x10, 0, 0); rmb = false; }
                    looking = m.Active; lock (gate0) { sawX = m.AtX; sawY = m.AtY; }
                } else { ushort k = gl.Step(x, y); if (k != 0) k = keys[k - 1]; if (k != held) { if (held != 0) Key(held, true); if (k != 0) Key(k, false); held = k; } }
            }
            return "Stopped with F8.";
        } finally { quit = true; letGo(); if (udp != null) udp.Dispose(); }
    }
}
'@
$scan = @{ Up = 0x148; Down = 0x150; Left = 0x14B; Right = 0x14D; A = 0x1E; D = 0x20; S = 0x1F; W = 0x11; Q = 0x10; E = 0x12; J = 0x24; L = 0x26; K = 0x25; I = 0x17 }
$keys = [uint16[]]@($LookKeys -split ',' | ForEach-Object { $k = $scan[$_.Trim()]; if (-not $k) { throw "Unknown key '$_' in -LookKeys. Use three of: $($scan.Keys -join ', ')" }; $k }); if ($keys.Count -ne 3) { throw '-LookKeys needs three keys: left,right,back' }
$learn = $RangeX -le 0 -and -not $NoWatch; if ($RangeX -le 0) { $RangeX = 1400 } # 1400 is only where the search starts
$edge = [Edge]::new($RangeX, $RangeY); $file = Join-Path $PSScriptRoot 'look-limit.txt'
if ($learn -and -not $Relearn -and -not $SelfTest -and (Test-Path -LiteralPath $file)) { $v = @("$(Get-Content -LiteralPath $file -TotalCount 1)" -split ' ' | Where-Object { $_ -match '^\d{3,5}$' } | ForEach-Object { [int]$_ }); if ($v.Count -eq 3 -and $v[0] -ge 300 -and $v[1] -ge 300 -and ($v | Measure-Object -Maximum).Maximum -le 20000) { $edge.Load($v[0], $v[1], $v[2]) } }
$save = [Action[double, double, double]] { param($l, $r, $y) try { Set-Content -LiteralPath $file -Value "$([int]$l) $([int]$r) $([int]$y)" } catch { } }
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
    $pic = { param($roof, $rest, $turn) $g = [byte[]]::new(16000); for ($y = 0; $y -lt 100; $y++) { for ($x = 0; $x -lt 160; $x++) { $dark = if ($rest) { $y -lt 14 -or ($y -gt 60 -and $x -gt 20) } elseif ($roof) { $y -lt 14 -or ($x + $turn) % 160 -lt 60 } else { $false }; $g[$y * 160 + $x] = if ($dark) { 10 } else { 120 } } }; , $g }
    $front = & $pic $true $true 0; $side = @(0..31 | ForEach-Object { , (& $pic $true $false ($_ * 5)) }); $out = & $pic $false $false 0; $night = [byte[]]::new(16000)
    $play = { param($edgeAt, $e, $frontPic, $seconds) $t = 1.0; $e.See($frontPic, $t, 0, 0, $true); $seen = 0; $last = 0; for ($i = 0; $i -lt $seconds * 20; $i++) { $t += 0.05; $cx = $e.X; $isOut = $cx -gt $edgeAt; if ($isOut) { $seen++; $last = $i }; $g = if ($isOut) { $out } else { $side[[int][math]::Floor($cx / 220) % 32] }; if ($frontPic -eq $night) { $g = $night }; $e.See($g, $t, $cx, 0, $false); $e.Grow($g, $t, 0.05, $cx) }; $seen, $last }
    foreach ($at in 700, 2000, 6000) { $e = [Edge]::new(1400, 450); $r = & $play $at $e $front 12; & $ok "edge at ${at}: found, stays inside afterwards ($([int]$e.X), $($r[0] * 50) ms outside)" ($e.Sure -and $e.X -lt $at -and $e.X -gt 0.6 * $at -and $r[1] -lt 200) }
    $e = [Edge]::new(1400, 450); $null = & $play 1 $e $front 12; & $ok 'stick still set to look: says so, keeps nothing' ($e.Say -like '*Unbind*' -and -not $e.Sure)
    $e = [Edge]::new(1400, 450); $e.See($front, 1, 0, 0, $true); 1..80 | ForEach-Object { $e.See($front, 1 + $_ * 0.05, 1400, 0, $false); $e.Grow($front, 1 + $_ * 0.05, 0.05, 1400) }; & $ok 'view does not turn: says so, does not reach further' ($e.Say -like '*Mouse Free Look*' -and $e.X -eq 1400)
    $e = [Edge]::new(1400, 450); $null = & $play 700 $e $night 5; & $ok 'in the dark nothing is learned or changed' (-not $e.Learned -and $e.X -eq 1400)
    $e = [Edge]::new(1400, 450); $null = & $play 2000 $e $front 12; $r = [int]$e.Side[1]; $f = [Edge]::new(1400, 450); $f.Load(1400, $r, 450); & $ok 'left and right have their own limit, and it survives a restart' ($e.Side[0] -eq 1400 -and $r -gt 1400 -and $f.Side[1] -eq $r -and $f.Learned -and -not $f.AllLearned)
    & $ok 'look keys are the arrow keys, marked as such' ($keys[0] -eq 0x14B -and $keys[1] -eq 0x14D -and $keys[2] -eq 0x150)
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
if ($learn -and -not $edge.AllLearned) { "First time: park in daylight in the driver's view, click R3 and hold the stick fully right for a few seconds, let go, then fully left. The view may slip outside for a moment while the tool finds the limit." }
"Ready. Leave this window open and play. While driving, click the right stick (R3):"
"  one buzz = free look on, two buzzes = normal views. F8 stops it. It also stops when Forza closes."
try { [FreeLook]::Run($m, $t, [bool]$InvertY, (-not $NoBuzz), $DataOutPort, $edge, $learn, $keys, $save) } finally { $one.ReleaseMutex(); $one.Dispose() }
