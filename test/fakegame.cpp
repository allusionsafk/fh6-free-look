// A stand-in for the game: same camera functions, same function table layout, a real DirectX window with the real ReShade, a scripted controller.
#define NOMINMAX
#include <windows.h>
#include <chrono>
#include <d3d11.h>
#include <roapi.h>
#include <windows.gaming.input.h>
#include <xinput.h>
#include <wrl/client.h>
#include <wrl/wrappers/corewrappers.h>
#include <cmath>
#include <malloc.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <atomic>
#include <mutex>
#include <algorithm>
#pragma comment(lib, "d3d11")
#pragma comment(lib, "dxgi")
#pragma comment(lib, "user32")
#pragma comment(lib, "runtimeobject")
#pragma section(".text", execute, read)
#define FN __declspec(allocate(".text")) extern const unsigned char
FN gView[] = {0x0f,0x10,0x81,0x50,0x06,0,0,0x48,0x8b,0xc2,0x0f,0x10,0x89,0x60,0x06,0,0,0x0f,0x29,0x02,0x0f,0x10,0x81,0x70,0x06,0,0,0x0f,0x29,0x4a,0x10,0x0f,0x10,0x89,0x80,0x06,0,0,0x0f,0x29,0x42,0x20,0x0f,0x29,0x4a,0x30,0xc3};
// the game's own bytes, then: convert four doubles to floats and store them
FN gPosF[] = {0xf2,0x0f,0x10,0x89,0xb0,0x06,0,0,0x48,0x8b,0xc2,0xf2,0x0f,0x10,0x91,0xa8,0x06,0,0,0xf2,0x0f,0x10,0x81,0xa0,0x06,0,0,0xf2,0x0f,0x10,0x99,0x98,0x06,0,0,0x66,0x0f,0x5a,0xdb,0xf3,0x0f,0x11,0x1a,0x66,0x0f,0x5a,0xc0,0xf3,0x0f,0x11,0x42,0x04,0x66,0x0f,0x5a,0xd2,0xf3,0x0f,0x11,0x52,0x08,0x66,0x0f,0x5a,0xc9,0xf3,0x0f,0x11,0x4a,0x0c,0xc3};
FN gPosD[] = {0x48,0x8b,0x81,0x98,0x06,0,0,0x48,0x89,0x02,0x48,0x8b,0x81,0xa0,0x06,0,0,0x48,0x89,0x42,0x08,0x48,0x8b,0x81,0xa8,0x06,0,0,0x48,0x89,0x42,0x10,0x48,0x8b,0x81,0xb0,0x06,0,0,0x48,0x89,0x42,0x18,0x48,0x8b,0xc2,0xc3};
FN gRet[] = {0xc3};
static const char locator[32] = "not code";
#define R4 gRet, gRet, gRet, gRet
#define R20 R4, R4, R4, R4, R4
extern const void *const table1[] = {locator, R4, R4, R4, gView, gRet, R20, R20, gPosF, gPosD, gRet, R20, gPosF, R20, locator};
extern const void *const table2[] = {locator, R4, R4, R4, gView, gRet, R20, R20, gPosF, gPosD, gRet, R20, gPosF, R4, locator};
enum { SV = 12, SF = 54, SD = 55 };
struct alignas(16) Cam { char b[0x800]; }; volatile Cam *gCam = nullptr; // the global the add-on should find
struct Entry { char s[16]; size_t len, cap; char pad[24]; void *obj, *ctl; }; static Entry list[24]; static char dummy[24][64]; static char longName[] = "NoWheelDriverCam";
bool unplugged = false, away = false; extern "C" __declspec(dllexport) bool TestFocus() { return !away; } // the controller is gone; another window is in front
XINPUT_GAMEPAD script{}; extern "C" __declspec(dllexport) DWORD WINAPI TestPad(DWORD i, XINPUT_STATE *s) { static DWORD n; if (i || unplugged) return ERROR_DEVICE_NOT_CONNECTED; s->dwPacketNumber = n++; s->Gamepad = script; return 0; }
void setup(Cam *c, const void *const *t, int active) {
    memset(c, 0, sizeof *c); const char *names[24] = {"FollowCam", "FollowCam2", "DriverCam", nullptr, "Hood", "BumperHigh"};
    for (int i = 0; i < 24; i++) { auto &e = list[i]; memset(&e, 0, sizeof e); std::string n = names[i] ? names[i] : "Cam" + std::to_string(i); if (i == 3) { *(char **)e.s = longName; e.len = 16; e.cap = 31; } else { memcpy(e.s, n.c_str(), n.size()); e.len = n.size(); e.cap = 15; } e.obj = dummy[i]; }
    *(const void **)c = t + 1; *(void **)(c->b + 1336) = list; *(void **)(c->b + 1344) = list + 24; *(void **)(c->b + 0x5C8) = dummy[active]; float *m = (float *)(c->b + 0x650); m[0] = m[5] = m[10] = m[15] = 1; *(double *)(c->b + 0x6b0) = 1;
}
void pose(double yaw, const double p[3], float m[16]) { double c = cos(yaw), s = sin(yaw), r[3] = {c, 0, -s}, u[3] = {0, 1, 0}, f[3] = {s, 0, c}; for (int i = 0; i < 3; i++) { m[4 * i] = (float)r[i]; m[4 * i + 1] = (float)u[i]; m[4 * i + 2] = (float)f[i]; m[4 * i + 3] = 0; } m[12] = -(float)(p[0] * r[0] + p[1] * r[1] + p[2] * r[2]); m[13] = -(float)p[1]; m[14] = -(float)(p[0] * f[0] + p[1] * f[1] + p[2] * f[2]); m[15] = 1; }
typedef void *(*G)(volatile void *, void *);
std::mutex busy; // the game never writes its camera while something reads it
int fails = 0; void check(bool ok, const char *what, double v = 0) { printf("%s %s (%.3f)\n", ok ? "ok  " : "FAIL", what, v); if (!ok) fails++; }

int keyDir = 0, keyCount = 0; extern "C" __declspec(dllexport) void TestKey(int dir, bool down) { keyCount++; keyDir = down ? dir : 0; } // instead of pressing real keys
// Everything of a program or library that must never change while it runs: all parts that cannot be written to.
std::string fixedParts(const char *name) { auto *m = (const char *)GetModuleHandleA(name); std::string r; if (!m) return r; auto *nt = (const IMAGE_NT_HEADERS *)(m + ((const IMAGE_DOS_HEADER *)m)->e_lfanew); auto *s = IMAGE_FIRST_SECTION(nt); for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) if (!(s[i].Characteristics & (IMAGE_SCN_MEM_WRITE | IMAGE_SCN_MEM_DISCARDABLE))) { r.append(m + s[i].VirtualAddress, s[i].Misc.VirtualSize); } return r; }

int main(int argc, char **argv) {
    std::string mode = argc > 1 ? argv[1] : "drive"; const char *watch[] = {nullptr, "xinput1_3.dll", "Windows.Gaming.Input.dll"}; std::string before[3]; before[0] = fixedParts(nullptr); Microsoft::WRL::ComPtr<IDXGIFactory> fac; CreateDXGIFactory(IID_PPV_ARGS(&fac)); // makes the loader bring in ReShade's dxgi.dll
    RoInitialize(RO_INIT_MULTITHREADED); WNDCLASSW wc{}; wc.lpfnWndProc = DefWindowProcW; wc.lpszClassName = L"fake"; RegisterClassW(&wc); HWND w = CreateWindowW(L"fake", L"fake", WS_POPUP, 0, 0, 640, 400, 0, 0, 0, 0); // never shown
    DXGI_SWAP_CHAIN_DESC sd{}; sd.BufferCount = 2; sd.BufferDesc = {640, 400, {60, 1}, DXGI_FORMAT_R8G8B8A8_UNORM}; sd.SampleDesc.Count = 1; sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; sd.OutputWindow = w; sd.Windowed = TRUE; Microsoft::WRL::ComPtr<IDXGISwapChain> sc; Microsoft::WRL::ComPtr<ID3D11Device> dev; Microsoft::WRL::ComPtr<ID3D11DeviceContext> ctx;
    if (FAILED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &sd, &sc, &dev, nullptr, &ctx))) { puts("FAIL no device"); return 2; }
    namespace gi = ABI::Windows::Gaming::Input; Microsoft::WRL::ComPtr<gi::IGamepadStatics> gs; RoGetActivationFactory(Microsoft::WRL::Wrappers::HStringReference(RuntimeClass_Windows_Gaming_Input_Gamepad).Get(), IID_PPV_ARGS(&gs)); Microsoft::WRL::ComPtr<gi::IGamepad> gp; { XINPUT_STATE xs{}; XInputGetState(0, &xs); } for (int i = 1; i < 3; i++) before[i] = fixedParts(watch[i]);
    Cam &A = *(Cam *)_aligned_malloc(sizeof(Cam), 16), &B = *(Cam *)_aligned_malloc(sizeof(Cam), 16); double T = 0, p[3] = {5230.5, 112.25, -3120.75}, yaw = 0.4, spin = 0.3; bool rewrite = true, feedback = false, frozen = false; setup(&A, table1, 2); gCam = &A; LARGE_INTEGER f, c0, c; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c0);
    double seenYaw = 0, seenPitch = 0, eye[3]{}, base[3]{}, worst = 0, slow = 0; int torn = 0; XINPUT_GAMEPAD gameSees{}; double wgiL = 0, wgiX = 0; int wgiB = 0; std::atomic<bool> stop{false}; std::atomic<int> tornOther{0};
    std::thread other([&] { while (!stop) { { std::lock_guard k(busy); volatile Cam *cm = gCam; alignas(16) float m[16]; alignas(16) double q[4]; auto t = *(G **)cm; t[SV](cm, m); t[SD](cm, q); double n = m[2] * m[2] + m[6] * m[6] + m[10] * m[10]; if (!(fabs(n - 1) < 0.01)) tornOther++; } Sleep(1); } }); // a second thread asks too, as in the real game
    auto step = [&](double seconds) { for (double e = T + seconds; T < e;) {
        double dt = 0.0125; T += dt; if (!frozen) { yaw += spin * dt; p[0] += 40 * dt * sin(yaw); p[2] += 40 * dt * cos(yaw); }
        volatile Cam *cm = gCam; alignas(16) float m[16], m2[16], pf[4]; alignas(16) double q[4] = {p[0], p[1], p[2], 1};
        if (rewrite) { pose(yaw, p, m); if (feedback) { float *o = (float *)(cm->b + 0x650); double was = atan2(o[2], o[10]); pose(was + spin * dt, p, m); } std::lock_guard k(busy); memcpy((void *)(cm->b + 0x650), m, 64); memcpy((void *)(cm->b + 0x698), q, 32); }
        auto t = *(G **)cm; LARGE_INTEGER a, b; QueryPerformanceCounter(&a); t[SV](cm, m); t[SF](cm, pf); t[SD](cm, q); t[SV](cm, m2); QueryPerformanceCounter(&b); slow = std::max(slow, (b.QuadPart - a.QuadPart) * 1e6 / f.QuadPart);
        if (memcmp(m, m2, 64)) torn++; double e1 = 0; for (int k = 0; k < 3; k++) e1 = std::max(e1, fabs(m[12 + k] + q[0] * m[k] + q[1] * m[4 + k] + q[2] * m[8 + k])); for (int k = 0; k < 3; k++) e1 = std::max(e1, fabs(pf[k] - q[k])); worst = std::max(worst, e1);
        double F[3] = {m[2], m[6], m[10]}; seenYaw = remainder(atan2(F[0], F[2]) - yaw, 2 * 3.14159265358979) * 57.29578; seenPitch = asin(F[1]) * 57.29578; double d[3] = {q[0] - p[0], q[1] - p[1], q[2] - p[2]}; eye[0] = d[0] * cos(yaw) - d[2] * sin(yaw); eye[1] = d[1]; eye[2] = d[0] * sin(yaw) + d[2] * cos(yaw);
        gameSees = {}; for (DWORD i = 0; i < 4; i++) { XINPUT_STATE xs{}; if (!XInputGetState(i, &xs) && abs(xs.Gamepad.sThumbRX) >= abs(gameSees.sThumbRX)) gameSees = xs.Gamepad; } // a real controller may already be number 1
        if (!gp) { Microsoft::WRL::ComPtr<ABI::Windows::Foundation::Collections::IVectorView<gi::Gamepad *>> v; unsigned n = 0; if (gs && SUCCEEDED(gs->get_Gamepads(&v)) && SUCCEEDED(v->get_Size(&n)) && n) v->GetAt(0, &gp); } if (gp) { gi::GamepadReading r{}; gp->GetCurrentReading(&r); wgiX = r.RightThumbstickX; wgiB = r.Buttons; wgiL = r.LeftThumbstickX; }
        sc->Present(0, 0); QueryPerformanceCounter(&c); double left = T - (double)(c.QuadPart - c0.QuadPart) / f.QuadPart; if (left > 0) Sleep((DWORD)(left * 1000)); else T -= left; } };
    auto stick = [&](double x, double y) { script.sThumbRX = (SHORT)(x * 32767); script.sThumbRY = (SHORT)(y * 32767); }; auto press = [&](WORD b) { script.wButtons = b; step(0.08); script.wButtons = 0; step(0.08); };
    auto still = [&](const char *w) { check(fabs(seenYaw) < 0.01 && fabs(seenPitch) < 0.01 && fabs(eye[0]) + fabs(eye[1]) + fabs(eye[2]) < 1e-6, w, seenYaw); };
    // The game ends without a goodbye, as the real one does. "die": right after the start. "r3die": after R3, once the start itself has run well (argv[2] seconds).
    if (mode == "die") { step(1); TerminateProcess(GetCurrentProcess(), 9); }
    if (mode == "r3die") { step(argc > 2 ? atof(argv[2]) : 5); press(XINPUT_GAMEPAD_RIGHT_THUMB); step(0.5); TerminateProcess(GetCurrentProcess(), *(const void *const **)gCam != table1 + 1 ? 9 : 8); } // 8: it was off
    if (mode == "well") { step(5); press(XINPUT_GAMEPAD_RIGHT_THUMB); step(3); TerminateProcess(GetCurrentProcess(), *(const void *const **)gCam != table1 + 1 ? 9 : 8); }
    step(2.5); bool hooked = *(const void *const **)gCam != table1 + 1; if (mode == "blocked") { check(!hooked, "after a failed start the add-on leaves the game alone"); press(XINPUT_GAMEPAD_RIGHT_THUMB); stick(1, 0); step(1); still("and changes nothing"); check(!keyCount, "and presses nothing"); } else check(hooked, "the add-on found the camera");
    if (mode == "drive") {
        stick(1, 0); step(1); still("free look off: the view is the game's own"); check(keyDir == 2, "and the game's look right key is held", keyDir); stick(-1, 0); step(0.2); check(keyDir == 1, "left", keyDir); stick(0, -1); step(0.2); check(keyDir == 3, "back", keyDir); stick(0, 1); step(0.2); check(!keyDir, "pushing up presses nothing"); stick(0, 0); step(0.2); check(!keyDir, "letting go lets the key go"); int keys0 = keyCount;
        press(XINPUT_GAMEPAD_RIGHT_THUMB); still("R3 alone moves nothing"); stick(1, 0); step(1.7); check(fabs(seenYaw - 150) < 0.5, "full right looks 150 degrees right", seenYaw); check(eye[0] > 0 && eye[0] < 0.05 && eye[2] > 0.15 && eye[2] < 0.19, "the head comes forward off the seat, not sideways", eye[2]);
        stick(-1, 0); step(1.7); check(fabs(seenYaw + 150) < 0.5, "full left looks 150 degrees left", seenYaw); stick(0, 1); step(1.7); check(fabs(seenPitch - 45) < 0.5 && fabs(seenYaw) < 0.5, "up", seenPitch); stick(0, -1); step(1.7); check(fabs(seenPitch + 40) < 0.5, "down", seenPitch);
        stick(0.5, 0); step(1.7); check(seenYaw > 25 && seenYaw < 75, "half way is a glance to the side", seenYaw); stick(0, 0); step(1.5); still("letting go faces forward again, exactly");
        double mx = 0, top = 0, old[2] = {seenYaw, 0}; stick(1, 0); auto now = [] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }; old[1] = now(); for (int i = 1; i <= 100; i++) { double b = seenYaw; step(0.0125); mx = std::max(mx, seenYaw - b); if (seenYaw > 150.6) mx = 999; if (i % 10 == 0) { double t = now(); top = std::max(top, (seenYaw - old[0]) / (t - old[1])); old[0] = seenYaw; old[1] = t; } } check(mx < 25, "it turns smoothly, no jump and no overshoot", mx); check(top > 300 && top < 385, "it turns at 360 degrees per second at most", top);
        check(keyCount == keys0, "free look on: no key is pressed"); stick(0, 0); step(0.3); press(XINPUT_GAMEPAD_RIGHT_THUMB); step(1.7); still("R3 again: back to the game's own view");
    } else if (mode == "edges") {
        press(XINPUT_GAMEPAD_RIGHT_THUMB); stick(1, 0); step(1); check(seenYaw > 149, "looking right", seenYaw); auto cam = [&](int i) { *(void **)(gCam->b + 0x5C8) = dummy[i]; };
        cam(0); step(0.1); still("changing to an outside camera: untouched at once"); press(XINPUT_GAMEPAD_RIGHT_THUMB); step(0.5); still("R3 does nothing in an outside camera"); check(keyDir == 2, "outside, the stick looks right as usual", keyDir); cam(9); step(0.3); check(keyDir == 2, "the key stays held in the game's look camera", keyDir); cam(3); step(1.7); check(!keyDir, "back in the seat the key is let go"); check(seenYaw > 149, "the second driver's view works too, still on", seenYaw); cam(2);
        press(XINPUT_GAMEPAD_START); frozen = true; step(1.7); still("pause menu: faces forward"); press(XINPUT_GAMEPAD_RIGHT_THUMB); stick(0, 0); step(0.3); stick(1, 0); step(1); still("pause menu: R3 and the stick are left to the menu"); check(!keyDir, "pause menu: no key is pressed"); press(XINPUT_GAMEPAD_START); frozen = false; step(1.6); check(seenYaw > 149, "driving on: works again", seenYaw);
        press(XINPUT_GAMEPAD_BACK); frozen = true; step(1); press(XINPUT_GAMEPAD_B); step(1.6); check(seenYaw > 149, "map closed with B while parked: works again", seenYaw); step(1); stick(-0.8, 0); step(1); check(seenYaw < -80, "parked, nothing moving: still follows the stick", seenYaw); frozen = false;
        rewrite = false; stick(1, 0); step(1.7); { alignas(16) float m[16]; (*(G **)gCam)[SV](gCam, m); } stick(0, 0); step(1.7); float *raw = (float *)(gCam->b + 0x650); alignas(16) float m[16]; pose(yaw, p, m); rewrite = true; step(0.1); still("a camera the game does not refresh: follows and returns"); (void)raw;
        stick(1, 0); step(1); { std::lock_guard k(busy); setup(&B, table2, 2); gCam = &B; memset(&A, 0, sizeof A); } step(4.5); check(*(const void *const **)&B != table2 + 1, "a new camera of the other kind is found by itself"); step(1); check(seenYaw > 149, "and works", seenYaw);
    } else if (mode == "lost") {
        press(XINPUT_GAMEPAD_RIGHT_THUMB); stick(1, 0); step(1); check(seenYaw > 149, "looking right", seenYaw); away = true; step(1.7); still("another window in front: faces forward, stick still held"); press(XINPUT_GAMEPAD_RIGHT_THUMB); step(0.3); check(!keyDir, "and presses nothing"); away = false; step(1.7); check(seenYaw > 149, "back in the game: still on, follows again", seenYaw);
        unplugged = true; step(1.7); still("controller gone while looking: faces forward"); check(!keyDir, "and holds no key"); unplugged = false; step(4); check(seenYaw > 149, "controller back: works again", seenYaw); stick(0, 0); step(0.3); press(XINPUT_GAMEPAD_RIGHT_THUMB); step(1.7); still("R3: off again");
        stick(1, 0); step(0.3); check(keyDir == 2, "off: the stick holds the look right key", keyDir); away = true; step(0.2); check(!keyDir, "another window in front: the key is let go", keyDir); away = false; step(0.3); unplugged = true; step(0.2); check(!keyDir, "controller gone: the key is let go", keyDir); unplugged = false; stick(0, 0); step(0.2);
    } else if (mode == "feedback") { feedback = true; spin = 0; press(XINPUT_GAMEPAD_RIGHT_THUMB); stick(1, 0); step(2); double a = seenYaw; step(1); check(fabs(seenYaw - a) < 1 && fabs(a - 150) < 1, "a game that builds on its own last view does not start spinning", a);
    } else if (mode == "pad") { // a real (virtual) controller, driven by run.py
        double xi = 0, look = 0; bool had = false; for (int i = 0; i < 560; i++) { step(0.0125); if (gp) had = true; look = std::max(look, seenYaw); if (fabs(seenYaw) > 5) xi = std::max(xi, fabs(gameSees.sThumbRX / 32767.0)); }
        check(had, "Windows shows the controller to the game"); check(look > 20, "the view turns with a real controller", look); check(xi > 0.5, "the game's own controller reading is untouched", xi); check(keyCount == 2, "the stick pressed and released one look key before R3", keyCount);
    }
    for (int i = 0; i < 3; i++) check(!before[i].empty() && before[i] == fixedParts(watch[i]), i ? watch[i] : "the game program in memory is unchanged, byte for byte", (double)before[i].size());
    stop = true; other.join(); check(torn == 0 && tornOther == 0, "every answer within one picture is the same", torn + tornOther); check(worst < 0.002, "view and position always agree (metres)", worst); printf("     slowest camera question: %.0f microseconds\n", slow);
    printf(fails ? "RESULT %s: %d FAILED\n" : "RESULT %s: all passed\n", mode.c_str(), fails); fflush(stdout); return fails ? 1 : 0;
}
