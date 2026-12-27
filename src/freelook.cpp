// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 ALLUSIONS
//
// FH6 Free Look: a ReShade add-on. Click the right stick (R3) in a driver's view to look around with it, over the shoulder included.
//
// How it works. Forza keeps one camera object. The renderer asks it for the view through three small functions. This add-on gives that one
// object its own copy of its function table, in which those three return the game's view turned by the stick. The game still thinks it is in
// the driver's seat, so it keeps drawing the cabin and everything outside that comes into view.
// Nothing in the game's files, its program or Windows is changed, on disk or in memory: only that one object. Version 0.4 also changed the
// table through which the game reads the controller, and the game closed at the splash screen, probably because of that. So this version leaves that alone, and the
// three Look actions have to be taken off the right stick in the game's settings. With free look off, the add-on presses the look keys instead.
// If the game ends twice in a row while the add-on is getting started, the add-on stays off after that (see Guard).
//
// The layout of the camera object and the idea of giving it its own function table come from HorizonLens (github.com/DVS-code/HorizonLens-FH6), GPL-3.0.
// Thank you. This file is GPL-3.0 as well.
#define NOMINMAX
#include <windows.h>
#include <xinput.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <vector>
#include "include/imgui.h"
#include "include/reshade.hpp"

extern "C" __declspec(dllexport) const char *NAME = "FH6 Free Look";
extern "C" __declspec(dllexport) const char *DESCRIPTION = "Click the right stick (R3) in the driver's view to look around, over your shoulder included. Click again for the normal views.";

namespace {
constexpr size_t VIEW = 0x650, POS = 0x698, ACTIVE = 0x5C8, LIST = 1336, ENTRY = 72, MAXM = 512;
constexpr double DEG = 3.14159265358979 / 180;
typedef void *(*Getter)(void *, void *);

// ---- settings (kept in ReShade.ini) ----
struct { float side = 150, up = 45, down = 40, lean = 0.28f, smooth = 0.16f, speed = 360, curve = 1.4f; bool invert = false, buzz = true, enabled = true; } cfg;
void say(const std::string &s, bool bad = false) { reshade::log::message(bad ? reshade::log::level::warning : reshade::log::level::info, s.c_str()); }
std::string headline = "Waiting for the game.";
void state(const char *s) { if (headline != s) { headline = s; say(s); } }

// ---- reading memory without ever crashing on a bad address ----
bool peek(const void *a, void *out, size_t n) { SIZE_T got = 0; return a && ReadProcessMemory(GetCurrentProcess(), a, out, n, &got) && got == n; }
template <class T> T peek(const void *a) { T v{}; peek(a, &v, sizeof v); return v; }
const char *at(const void *p, size_t o) { return static_cast<const char *>(p) + o; }

// ---- the look itself ----
struct Mat { float v[16]; };
struct Look { double yaw = 0, pitch = 0, vy = 0, vp = 0; // where the head is, and how fast it turns
    // Critically damped: quick, no overshoot, no jerk. Never faster than `most` per second: DLSS and frame generation build each picture from the ones before,
    // and a view that jumps 20-30 degrees between two pictures leaves them nothing to build on, so the scenery outside smears and doubles.
    void step(double ty, double tp, double dt, double tau, double most) {
        if (tau < 0.005) { yaw += std::clamp(ty - yaw, -most * dt, most * dt); pitch += std::clamp(tp - pitch, -most * dt, most * dt); vy = vp = 0; return; }
        double w = 2 / tau, e = exp(-w * dt), far_ = most * tau; auto one = [&](double &x, double &v, double t) { t = x + std::clamp(t - x, -far_, far_); double d = x - t, k = (v + w * d) * dt; v = (v - w * k) * e; x = t + (d + k) * e; };
        one(yaw, vy, ty); one(pitch, vp, tp); if (ty == 0 && tp == 0 && fabs(yaw) < 0.05 * DEG && fabs(pitch) < 0.05 * DEG) yaw = pitch = vy = vp = 0;
    }
};
// Turns the game's view by yaw (right +) and pitch (up +) as a head on a neck would, and gives the new view and how far the eyes moved.
void turn(const Mat &in, double yaw, double pitch, double leanMax, Mat &out, double move[3]) {
    double r[3], u[3], f[3], p[3], R[3], U[3], F[3], H[3]; for (int i = 0; i < 3; i++) { r[i] = in.v[4 * i]; u[i] = in.v[4 * i + 1]; f[i] = in.v[4 * i + 2]; }
    for (int i = 0; i < 3; i++) p[i] = -(in.v[12] * r[i] + in.v[13] * u[i] + in.v[14] * f[i]);
    double cy = cos(yaw), sy = sin(yaw), cp = cos(pitch), sp = sin(pitch);
    // The eyes swing round the neck. Past 40 degrees the shoulders come along: the head moves forward, away from the headrest, or the seat would fill the view.
    // Only forward: 0.5 also leaned sideways, and in low cars that put the head through the driver's window. Tracing the path through the cabins of a quarter
    // of the game's cars, both seats and both ways: 28 cm forward and nothing sideways keeps clear of the glass best and has the least seat in view.
    double t = std::clamp((fabs(yaw) / DEG - 40) / 90, 0.0, 1.0), lean = leanMax * t * t * (3 - 2 * t);
    for (int i = 0; i < 3; i++) { H[i] = f[i] * cy + r[i] * sy; R[i] = r[i] * cy - f[i] * sy; F[i] = H[i] * cp + u[i] * sp; U[i] = u[i] * cp - H[i] * sp; move[i] = 0.06 * (H[i] - f[i]) + lean * f[i]; }
    for (int i = 0; i < 3; i++) { out.v[4 * i] = (float)R[i]; out.v[4 * i + 1] = (float)U[i]; out.v[4 * i + 2] = (float)F[i]; out.v[4 * i + 3] = in.v[4 * i + 3]; p[i] += move[i]; }
    out.v[12] = -(float)(p[0] * R[0] + p[1] * R[1] + p[2] * R[2]); out.v[13] = -(float)(p[0] * U[0] + p[1] * U[1] + p[2] * U[2]); out.v[14] = -(float)(p[0] * F[0] + p[1] * F[1] + p[2] * F[2]); out.v[15] = in.v[15];
}
bool sane(const Mat &m) { // a real camera: three straight axes at right angles
    for (float x : m.v) if (!std::isfinite(x) || fabs(x) > 1e6f) return false;
    auto d = [&](int a, int b) { return (double)m.v[a] * m.v[b] + (double)m.v[a + 4] * m.v[b + 4] + (double)m.v[a + 8] * m.v[b + 8]; };
    return fabs(m.v[15] - 1) < 0.02 && fabs(d(0, 0) - 1) < 0.04 && fabs(d(1, 1) - 1) < 0.04 && fabs(d(2, 2) - 1) < 0.04 && fabs(d(0, 1)) < 0.03 && fabs(d(0, 2)) < 0.03 && fabs(d(1, 2)) < 0.03;
}
double between(const Mat &a, const Mat &b) { return acos(std::clamp((double)a.v[2] * b.v[2] + (double)a.v[6] * b.v[6] + (double)a.v[10] * b.v[10], -1.0, 1.0)); }

// ---- the camera object ----
struct Code { void **table; int n, view, posD; std::vector<int> posF; };
std::vector<Code> codes; bool searched = false; const char *image, *imageEnd;
char *cam = nullptr; void **original = nullptr; void *copy[MAXM + 1]; Getter oView, oPosF, oPosD; bool writeBack = true;
SRWLOCK lock = SRWLOCK_INIT; Mat src, shown, clean; double srcPos[4], shownPos[4], cleanPos[4]; int echo = 0; bool turned = false; unsigned doneAt = 0; // all guarded by lock
std::atomic<unsigned> frames{0}, moving{0}; std::atomic<double> aYaw{0}, aPitch{0}, aLean{0.28};

void view(char *self, Mat *m, double *p) { // called by the renderer, several times per picture: always the same answer within one picture
    AcquireSRWLockExclusive(&lock);
    Mat now; double nowPos[4]; memcpy(&now, self + VIEW, 64); memcpy(nowPos, self + POS, 32); unsigned fr = frames;
    bool fresh = memcmp(&now, turned && writeBack ? &shown : &src, 64) != 0; // the game has written a new view since we last looked
    if (fresh || fr - doneAt > 1) {
        if (fresh) {
            if (!turned) { clean = now; memcpy(cleanPos, nowPos, 32); echo = 0; }
            else if (writeBack && between(src, shown) > 3 * DEG) { echo = between(now, shown) < 0.2 * between(now, src) ? echo + 1 : 0; if (echo > 1) { writeBack = false; now = clean; memcpy(nowPos, cleanPos, 32); memcpy(self + VIEW, &clean, 64); memcpy(self + POS, cleanPos, 32); } } // the game builds on what we wrote: put its own view back and stop writing
            if (memcmp(&now, &src, 64)) moving++;
            src = now; memcpy(srcPos, nowPos, 32);
        }
        double y = aYaw, q = aPitch; doneAt = fr;
        if ((y != 0 || q != 0) && sane(src)) {
            double mv[3]; turn(src, y, q, aLean, shown, mv); for (int i = 0; i < 4; i++) shownPos[i] = srcPos[i] + (i < 3 ? mv[i] : 0);
            turned = true; if (writeBack) { memcpy(self + VIEW, &shown, 64); memcpy(self + POS, shownPos, 32); }
        } else { if (turned && !fresh && writeBack) { memcpy(self + VIEW, &src, 64); memcpy(self + POS, srcPos, 32); memcpy(&now, &src, 64); memcpy(nowPos, srcPos, 32); } turned = false; }
    }
    if (m) *m = turned ? shown : now; if (p) memcpy(p, turned ? shownPos : nowPos, 32); // also when not turned: another thread may be reading while we put the view back
    ReleaseSRWLockExclusive(&lock);
}
void *hView(void *s, void *o) { void *r = oView(s, o); if (s == cam) { Mat m; view((char *)s, &m, nullptr); memcpy(o, &m, 64); } return r; }
void *hPosF(void *s, void *o) { void *r = oPosF(s, o); double p[4]; if (s == cam) { view((char *)s, nullptr, p); float *f = (float *)o; for (int i = 0; i < 3; i++) f[i] = (float)p[i]; } return r; }
void *hPosD(void *s, void *o) { void *r = oPosD(s, o); double p[4]; if (s == cam) { view((char *)s, nullptr, p); memcpy(o, p, 24); } return r; }

const unsigned char SV[] = {0x0f,0x10,0x81,0x50,0x06,0,0,0x48,0x8b,0xc2,0x0f,0x10,0x89,0x60,0x06,0,0,0x0f,0x29,0x02,0x0f,0x10,0x81,0x70,0x06,0,0,0x0f,0x29,0x4a,0x10,0x0f,0x10,0x89,0x80,0x06,0,0,0x0f,0x29,0x42,0x20,0x0f,0x29,0x4a,0x30,0xc3};
const unsigned char SF[] = {0xf2,0x0f,0x10,0x89,0xb0,0x06,0,0,0x48,0x8b,0xc2,0xf2,0x0f,0x10,0x91,0xa8,0x06,0,0,0xf2,0x0f,0x10,0x81,0xa0,0x06,0,0,0xf2,0x0f,0x10,0x99,0x98,0x06,0,0};
const unsigned char SD[] = {0x48,0x8b,0x81,0x98,0x06,0,0,0x48,0x89,0x02,0x48,0x8b,0x81,0xa0,0x06,0,0,0x48,0x89,0x42,0x08,0x48,0x8b,0x81,0xa8,0x06,0,0,0x48,0x89,0x42,0x10,0x48,0x8b,0x81,0xb0,0x06,0,0,0x48,0x89,0x42,0x18,0x48,0x8b,0xc2,0xc3};
template <size_t N> std::vector<const void *> find(const char *a, const char *e, const unsigned char (&s)[N]) { std::vector<const void *> r; std::boyer_moore_horspool_searcher look((const char *)s, (const char *)s + N); while ((a = std::search(a, e, look)) != e) r.push_back(a++); return r; }

struct Part { const char *a, *e; bool code, write; }; std::vector<Part> parts;
bool inCode(const void *p) { for (auto &s : parts) if (s.code && p >= s.a && p < s.e) return true; return false; }
bool readable(const char *a, const char *e) { while (a < e) { MEMORY_BASIC_INFORMATION i; if (!VirtualQuery(a, &i, sizeof i) || i.State != MEM_COMMIT || !(i.Protect & 0xEE) || (i.Protect & PAGE_GUARD)) return false; a = (const char *)i.BaseAddress + i.RegionSize; } return true; }
void findCode(const char *program) { // the three functions, then the tables that list them. All in the running program, so it survives game updates that only move things.
    image = program; auto *nt = (const IMAGE_NT_HEADERS *)(image + ((const IMAGE_DOS_HEADER *)image)->e_lfanew); imageEnd = image + nt->OptionalHeader.SizeOfImage; auto *s = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) parts.push_back({image + s[i].VirtualAddress, image + s[i].VirtualAddress + s[i].Misc.VirtualSize, !!(s[i].Characteristics & IMAGE_SCN_MEM_EXECUTE), !!(s[i].Characteristics & IMAGE_SCN_MEM_WRITE)});
    parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Part &p) { return !readable(p.a, p.e); }), parts.end());
    std::vector<const void *> v, f, d; auto add = [](auto &to, auto from) { to.insert(to.end(), from.begin(), from.end()); }; auto has = [](auto &l, const void *p) { return std::find(l.begin(), l.end(), p) != l.end(); };
    for (auto &p : parts) if (p.code) { add(v, find(p.a, p.e, SV)); add(f, find(p.a, p.e, SF)); add(d, find(p.a, p.e, SD)); }
    if (v.empty() || f.empty() || d.empty()) return;
    for (auto &p : parts) if (!p.code && !p.write) for (auto *q = (void **)p.a; q < (void **)p.e; q++) if (has(v, *q)) {
        void **t = q; while ((char *)(t - 1) > p.a && inCode(t[-1])) t--; int n = 0; while (n < (int)MAXM && t + n < (void **)p.e && inCode(t[n])) n++;
        Code c{t, n, (int)(q - t), -1, {}}; for (int i = 0; i < n; i++) { if (has(f, t[i])) c.posF.push_back(i); if (has(d, t[i]) && c.posD < 0) c.posD = i; }
        if (n >= 8 && n < (int)MAXM && c.posD >= 0 && !c.posF.empty()) codes.push_back(c);
    }
}
const Code *codeOf(void *table) { for (auto &c : codes) if (c.table == table) return &c; return nullptr; }
std::string cameraName(const char *o, int which = -1) { // which < 0: the camera in use. Empty if this is not a camera object.
    const char *a = peek<const char *>(at(o, LIST)), *e = peek<const char *>(at(o, LIST + 8)); size_t n = a && e > a ? (e - a) / ENTRY : 0; if (n < 20 || n > 64 || (e - a) % ENTRY) return "";
    void *use = peek<void *>(at(o, ACTIVE)); for (size_t i = 0; i < n; i++) { struct { char s[16]; size_t len, cap; char pad[24]; void *obj, *ctl; } x; static_assert(sizeof x == ENTRY); if (!peek(a + i * ENTRY, &x, ENTRY)) return ""; if (which < 0 ? x.obj != use || !use : (int)i != which) continue; if (!x.len || x.len > 63) return "?"; char b[64]{}; if (x.cap > 15 ? !peek(*(char **)x.s, b, x.len) : (memcpy(b, x.s, 16), false)) return "?"; return b; } return "none";
}
bool plain(const void *p) { MEMORY_BASIC_INFORMATION i; return VirtualQuery(p, &i, sizeof i) && i.State == MEM_COMMIT && i.Type == MEM_PRIVATE && i.Protect == PAGE_READWRITE; }
bool isCamera(const char *o) { Mat m; return codeOf(peek<void *>(o)) && peek(at(o, VIEW), &m, 64) && sane(m) && cameraName(o, 2) == "DriverCam"; }
std::vector<char *> queue; size_t qi = 0; const char *slot = nullptr; double nextPass = 0; int passes = 0; const char *heap = nullptr;
char *findCamera(double t) { // a small share per picture, so the game never stutters
    auto ok = [](const char *o) { return !((size_t)o & 7) && plain(o) && isCamera(o); };
    if (slot) if (char *o = peek<char *>(slot); ok(o)) return o;
    if (qi < queue.size()) { for (int k = 0; k < 1500 && qi < queue.size(); k++) { char *o = queue[qi++]; if (plain(o) && codeOf(peek<void *>(o)) && ok(o)) { for (auto &p : parts) if (p.write) for (auto *q = (char **)p.a; q + 1 <= (char **)p.e; q++) if (*q == o) { slot = (const char *)q; return o; } return o; } } return nullptr; }
    if (heap) { // only if the program's own data did not lead to it: look through its memory, 2 MB per picture
        static std::vector<char> b(1 << 20); int reads = 0;
        for (int k = 0; k < 400 && reads < 2; k++) {
            MEMORY_BASIC_INFORMATION i; if (!VirtualQuery(heap, &i, sizeof i)) { heap = nullptr; return nullptr; } const char *e = (const char *)i.BaseAddress + i.RegionSize;
            if (i.State != MEM_COMMIT || i.Type != MEM_PRIVATE || i.Protect != PAGE_READWRITE) { heap = e; continue; }
            size_t n = std::min<size_t>(b.size(), e - heap); reads++; if (peek(heap, b.data(), n)) for (size_t j = 0; j + 8 <= n; j += 8) if (codeOf(*(void **)&b[j]) && ok(heap + j)) return const_cast<char *>(heap + j);
            heap += n;
        }
        return nullptr;
    }
    if (t < nextPass) return nullptr; nextPass = t + 3; queue.clear(); qi = 0; if (++passes % 10 == 0) { heap = (const char *)0x10000; return nullptr; }
    for (auto &p : parts) if (p.write) for (auto *q = (char **)p.a; q + 1 <= (char **)p.e; q++) if ((size_t)*q > 0x10000 && (size_t)*q < 0x7ffffffffff8 && !((size_t)*q & 7) && (*q < image || *q >= imageEnd)) queue.push_back(*q);
    std::sort(queue.begin(), queue.end()); queue.erase(std::unique(queue.begin(), queue.end()), queue.end()); return nullptr;
}
void attach(char *o) {
    void **t = *(void ***)o; const Code *c = codeOf(t); if (!c) return; memcpy(copy, t - 1, (c->n + 1) * 8); oView = (Getter)t[c->view]; oPosF = (Getter)t[c->posF[0]]; oPosD = (Getter)t[c->posD];
    copy[1 + c->view] = hView; copy[1 + c->posD] = hPosD; for (int i : c->posF) copy[1 + i] = hPosF; memcpy(&shown, o + VIEW, 64); src = clean = shown; memcpy(srcPos, o + POS, 32); memcpy(cleanPos, o + POS, 32); turned = false; original = t; cam = o; MemoryBarrier(); if (InterlockedCompareExchangePointer((void **)o, copy + 1, t) != t) cam = nullptr;
}
void detach() { if (cam && peek<void *>(cam) == copy + 1) { aYaw = aPitch = 0; AcquireSRWLockExclusive(&lock); if (turned && writeBack && !memcmp(cam + VIEW, &shown, 64)) { memcpy(cam + VIEW, &src, 64); memcpy(cam + POS, srcPos, 32); } turned = false; ReleaseSRWLockExclusive(&lock); InterlockedCompareExchangePointer((void **)cam, original, copy + 1); } cam = nullptr; }

typedef DWORD(WINAPI *GetState)(DWORD, XINPUT_STATE *); GetState readPad = nullptr;
int testing() { static int t = [] { char b[8]{}; GetEnvironmentVariableA("FREELOOK_TEST", b, 8); return atoi(b); }(); return t; } // set only by test\run.py
struct { bool there[4]{}; double look[4]{}; XINPUT_GAMEPAD s{}; int use = -1; } pad; // the controller you touched last
void readPads(double t) {
    if (!readPad) { HMODULE x = LoadLibraryExW(L"xinput1_4.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32); readPad = x ? (GetState)GetProcAddress(x, "XInputGetState") : nullptr; if (GetState p = testing() == 1 ? (GetState)GetProcAddress(GetModuleHandleW(nullptr), "TestPad") : nullptr) readPad = p; if (!readPad) return; for (int i = 0; i < 4; i++) pad.look[i] = t + 0.2 * i; }
    XINPUT_GAMEPAD got{}; bool have = false; for (int i = 0; i < 4; i++) { if (!pad.there[i] && t < pad.look[i]) continue; XINPUT_STATE s{}; pad.there[i] = readPad(i, &s) == 0; if (!pad.there[i]) { pad.look[i] = t + 2; continue; } // asking for a missing controller is slow, so seldom
        auto &g = s.Gamepad; bool touched = g.wButtons || abs(g.sThumbLX) > 12000 || abs(g.sThumbRX) > 12000 || abs(g.sThumbRY) > 12000 || g.bRightTrigger > 60; if (pad.use < 0 || !pad.there[pad.use] || touched) pad.use = i; if (pad.use == i) { got = g; have = true; } }
    pad.s = have ? got : XINPUT_GAMEPAD{}; if (!have) pad.use = -1;
}
double buzzAt = -1; int buzzLeft = 0; void buzz(double t) { static bool on; if (t < buzzAt || (!buzzLeft && !on)) return; static auto set = (DWORD(WINAPI *)(DWORD, XINPUT_VIBRATION *))GetProcAddress(GetModuleHandleW(L"xinput1_4.dll"), "XInputSetState"); on = !on; if (on) buzzLeft--; XINPUT_VIBRATION v{(WORD)(on ? 26000 : 0), (WORD)(on ? 26000 : 0)}; if (set && pad.use >= 0) set(pad.use, &v); buzzAt = t + (on ? 0.11 : 0.09); }

// ---- the normal views: the stick presses the game's own look keys (the arrow keys) ----
struct { int dir = 0; bool down = false; } glance; // 1 left, 2 right, 3 back
void key(int dir, bool down) { static auto fake = testing() ? (void (*)(int, bool))GetProcAddress(GetModuleHandleW(nullptr), "TestKey") : nullptr; if (testing()) { if (fake) fake(dir, down); return; } const WORD scan[] = {0, 0x4B, 0x4D, 0x50}; INPUT i{}; i.type = INPUT_KEYBOARD; i.ki.wScan = scan[dir]; i.ki.dwFlags = KEYEVENTF_SCANCODE | KEYEVENTF_EXTENDEDKEY | (down ? 0 : KEYEVENTF_KEYUP); SendInput(1, &i, sizeof i); }
void look(double x, double y, bool mayStart) { // easier to hold than to start, so it does not flicker
    double r = sqrt(x * x + y * y), ax = fabs(x), ay = fabs(y); int d = 0; if (r >= (glance.dir ? 0.35 : 0.55)) { bool side = ax > ay * (glance.dir == 1 || glance.dir == 2 ? 0.8 : 1.25) || (!glance.dir && ax >= ay); d = side ? (x < 0 ? 1 : 2) : y < 0 ? 3 : 0; }
    if (!glance.dir && !mayStart) d = 0; if (d == glance.dir) return; if (glance.dir) key(glance.dir, false); glance.dir = d; if (d) key(d, true);
}

// ---- Guard: what fails twice in a row must not fail a third time ----
// The game ends without telling add-ons, so somebody closing it looks just like a crash. The small file FreeLook.busy holds two digits: how many times in a row the
// game ended [0] while the add-on was starting or taking hold of a new camera, and [1] just after the first R3 click. Each goes back to 0 once that part has run well for a while.
// One early end means nothing, two in a row switch the add-on off (FreeLook.off) until someone clicks Try again.
struct { std::wstring busy, off; int ends[2]{}; double until[2]{}; bool blocked = false; } guard; HMODULE self;
bool exists(const std::wstring &f) { return GetFileAttributesW(f.c_str()) != INVALID_FILE_ATTRIBUTES; }
double guardTime(double seconds) { return testing() ? seconds / 20 : seconds; }
bool guardSave() {
    if (!guard.ends[0] && !guard.ends[1]) { DeleteFileW(guard.busy.c_str()); return true; }
    HANDLE h = CreateFileW(guard.busy.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr); if (h == INVALID_HANDLE_VALUE) return false;
    char b[2] = {(char)('0' + std::min(guard.ends[0], 9)), (char)('0' + std::min(guard.ends[1], 9))}; DWORD n = 0; bool ok = WriteFile(h, b, 2, &n, nullptr) && n == 2; CloseHandle(h); return ok;
}
void guardStart() {
    wchar_t p[MAX_PATH]; GetModuleFileNameW(self, p, MAX_PATH); std::wstring d = p; d = d.substr(0, d.rfind(L'.')); guard.busy = d + L".busy"; guard.off = d + L".off";
    if (exists(guard.busy)) { // an empty or unreadable file (0.5.3 and older wrote empty ones) counts as one early end
        char b[2] = {'1', '0'}; DWORD n = 0; HANDLE h = CreateFileW(guard.busy.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h != INVALID_HANDLE_VALUE) { char r[2]; if (ReadFile(h, r, 2, &n, nullptr) && n == 2 && r[0] >= '0' && r[0] <= '9' && r[1] >= '0' && r[1] <= '9') b[0] = r[0], b[1] = r[1]; CloseHandle(h); }
        guard.ends[0] = b[0] - '0'; guard.ends[1] = b[1] - '0'; if (guard.ends[0] > 1 || guard.ends[1] > 1) MoveFileExW(guard.busy.c_str(), guard.off.c_str(), MOVEFILE_REPLACE_EXISTING);
    }
    guard.blocked = exists(guard.off);
}
bool guardBusy(int part, double until) { if (!guard.until[part]) guard.ends[part]++; guard.until[part] = std::max(guard.until[part], until); return guardSave(); }
void guardDone(int part) { if (!guard.until[part]) return; guard.until[part] = 0; guard.ends[part] = 0; guardSave(); }

// ---- once per picture ----
Look head; bool freeOn = false, menu = false; WORD was = 0; double lastT = 0, menuAt = 0, still = 0; unsigned movedAt = 0; std::string camName; bool stickTold = false; double pushedAt = -9;
double clock_() { static LARGE_INTEGER f; if (!f.QuadPart) QueryPerformanceFrequency(&f); LARGE_INTEGER c; QueryPerformanceCounter(&c); return (double)c.QuadPart / f.QuadPart; }
bool focused() { DWORD p = 0; GetWindowThreadProcessId(GetForegroundWindow(), &p); static auto fake = testing() ? (bool (*)())GetProcAddress(GetModuleHandleW(nullptr), "TestFocus") : nullptr; return testing() ? !fake || fake() : p == GetCurrentProcessId(); }
SRWLOCK turnLock = SRWLOCK_INIT; struct Turn { bool mine = TryAcquireSRWLockExclusive(&turnLock); ~Turn() { if (mine) ReleaseSRWLockExclusive(&turnLock); } }; // the game shows pictures from more than one thread: one at a time, the other skips its turn
void onPresent(reshade::api::effect_runtime *) {
    Turn one; if (!one.mine) return;
    double t = clock_(), dt = std::clamp(t - lastT, 0.0, 0.1); lastT = t; frames++;
    if (!searched) {
        searched = true; guardStart(); if (guard.blocked) { state("Off, because the game closed twice in a row while free look was getting started. If you closed it yourself, that is fine: click Try again to use it from the next start. Until then, the right stick needs its three Look actions back."); return; }
        if (!guardBusy(0, t + guardTime(60))) { guard.blocked = true; state("Off, because it cannot write its small safety file in the game folder."); return; } findCode((const char *)GetModuleHandleW(nullptr)); if (codes.empty()) { guardDone(0); state("This game version stores its camera differently, so free look is off. It needs an update. Until then, the right stick needs its three Look actions back."); return; }
        char b[90]; snprintf(b, 90, "Camera code found: %d table(s), %d functions.", (int)codes.size(), codes[0].n); say(b);
    }
    if (guard.blocked || codes.empty()) return;
    for (int p = 0; p < 2; p++) if (guard.until[p] && t > guard.until[p]) { guardDone(p); say("Running well."); }
    if (cam && peek<void *>(cam) != copy + 1) { cam = nullptr; head = Look(); aYaw = aPitch = 0; say("The game made a new camera."); }
    if (!cam) { look(0, 0, false); camName.clear(); state("Looking for the camera. It appears once you are driving. If it never does, this game version is not supported."); if (char *o = cfg.enabled ? findCamera(t) : nullptr) { guardBusy(0, t + guardTime(20)); attach(o); if (cam) state("Ready. Click the right stick in the driver's view."); } if (!cam) return; }
    if (std::string n = cameraName(cam); n != camName) { camName = n; say("Camera: " + n); }
    bool seat = camName == "DriverCam" || camName == "NoWheelDriverCam", driving = seat || camName == "FollowCam" || camName == "FollowCam2" || camName == "FollowCamExtended" || camName == "Hood" || camName == "BumperHigh";
    readPads(t); WORD now = pad.s.wButtons, hit = now & ~was; was = now;
    // Menus. The pause menu and the map keep the driver's camera, but the picture behind them stands still.
    if (hit & (XINPUT_GAMEPAD_START | XINPUT_GAMEPAD_BACK)) { menu = !menu || t - menuAt < 0.7; menuAt = t; still = 0; } else if (menu && (hit & XINPUT_GAMEPAD_B)) menuAt = std::max(menuAt, t - 0.4), still = -1;
    unsigned mv = moving; if (menu && t - menuAt > 0.7) { still = mv != movedAt ? still + dt : (still < 0 ? still : 0); if (still > 0.3 || still < 0) menu = false; } movedAt = mv;
    bool can = cfg.enabled && seat && !menu && focused();
    if (can && (hit & XINPUT_GAMEPAD_RIGHT_THUMB)) { freeOn = !freeOn; static bool first = true; if (first) { first = false; guardBusy(1, t + guardTime(30)); } say(freeOn ? "Free look on" : "Free look off"); if (cfg.buzz) buzzLeft = freeOn ? 1 : 2; }
    double x = pad.s.sThumbRX / 32767.0, y = pad.s.sThumbRY / 32767.0, r = sqrt(x * x + y * y), dead = 0.15, ty = 0, tp = 0;
    if (can && freeOn && r > dead) { double k = pow(std::min(1.0, (r - dead) / (1 - dead)), cfg.curve) / r; ty = x * k * cfg.side * DEG; tp = y * k * (cfg.invert ? -1 : 1); tp *= (tp > 0 ? cfg.up : cfg.down) * DEG; }
    if (cfg.enabled && !menu && focused() && !(seat && freeOn)) look(x, y, driving); else look(0, 0, false);
    // Free look on, stick pushed, and the game left the driver's seat: its own look actions are still on the stick.
    bool pushed = freeOn && r > 0.5; if (pushed && seat) pushedAt = t; if (!seat && !driving && pushed && !glance.dir && t - pushedAt < 0.3 && !stickTold) { stickTold = true; state("The game still moves its own cameras with the right stick. In Forza: Controls, Controller, remove Look Left, Look Right and Look Back from the right stick."); if (cfg.buzz) buzzLeft = 4; }
    if (!seat) head = Look(); else head.step(ty, tp, dt, cfg.smooth, cfg.speed * DEG); aLean = cfg.lean; aYaw = head.yaw; aPitch = head.pitch;
    buzz(t);
    static bool told; if (!writeBack && !told) { told = true; say("The game builds on its own last view, so only the drawn view is turned."); }
}
// The game closes its picture while the stick is still held: let go of the arrow key, or Windows keeps it pressed after the game is gone.
void onEnd(reshade::api::effect_runtime *) { Turn one; if (one.mine) look(0, 0, false); }
void onOverlay(reshade::api::effect_runtime *) {
    Turn one; if (!one.mine) return;
    ImGui::TextWrapped("%s", headline.c_str()); if (guard.blocked && exists(guard.off) && ImGui::Button("Try again")) { DeleteFileW(guard.off.c_str()); state("Free look will try again the next time you start the game."); } ImGui::TextWrapped("Camera: %s   Free look: %s   Controller: %s", camName.empty() ? "-" : camName.c_str(), freeOn ? "on" : "off", pad.use >= 0 ? "found" : "none"); bool c = false;
    auto f = [&](const char *key, const char *label, float &v, float a, float b, const char *fmt) { if (ImGui::SliderFloat(label, &v, a, b, fmt)) { v = std::clamp(v, a, b); reshade::set_config_value(nullptr, "FREELOOK", key, v); } }; auto b = [&](const char *key, const char *label, bool &v) { if (ImGui::Checkbox(label, &v)) { reshade::set_config_value(nullptr, "FREELOOK", key, v); c = true; } };
    b("Enabled", "Enabled", cfg.enabled); f("Side", "How far to the side", cfg.side, 60, 170, "%.0f degrees"); f("Up", "How far up", cfg.up, 10, 80, "%.0f degrees"); f("Down", "How far down", cfg.down, 10, 70, "%.0f degrees"); f("Lean", "Lean when looking back", cfg.lean, 0, 0.35f, "%.2f m"); f("Smooth", "Smoothness", cfg.smooth, 0, 0.4f, "%.2f s"); f("Speed", "Fastest turn (lower = less smearing)", cfg.speed, 120, 1500, "%.0f degrees per second"); f("Curve", "Fine control near the middle", cfg.curve, 1, 3, "%.1f"); b("Invert", "Invert up and down", cfg.invert); b("Buzz", "Buzz when switching", cfg.buzz);
}
void loadSettings() { auto f = [](const char *k, float &v, float a, float b) { reshade::get_config_value(nullptr, "FREELOOK", k, v); v = std::isfinite(v) ? std::clamp(v, a, b) : a; }; auto b = [](const char *k, bool &v) { reshade::get_config_value(nullptr, "FREELOOK", k, v); }; f("Side", cfg.side, 60, 170); f("Up", cfg.up, 10, 80); f("Down", cfg.down, 10, 70); f("Lean", cfg.lean, 0, 0.35f); f("Smooth", cfg.smooth, 0, 0.4f); f("Speed", cfg.speed, 120, 1500); f("Curve", cfg.curve, 1, 3); b("Invert", cfg.invert); b("Buzz", cfg.buzz); b("Enabled", cfg.enabled); }
} // namespace

BOOL WINAPI DllMain(HMODULE m, DWORD why, LPVOID ending) {
    if (why == DLL_PROCESS_ATTACH) { self = m; DisableThreadLibraryCalls(m); if (!reshade::register_addon(m)) return FALSE; loadSettings(); reshade::register_event<reshade::addon_event::reshade_present>(onPresent); reshade::register_event<reshade::addon_event::destroy_effect_runtime>(onEnd); reshade::register_overlay(nullptr, onOverlay); }
    else if (why == DLL_PROCESS_DETACH) { if (!ending) { if (glance.dir) key(glance.dir, false); detach(); guardDone(0); guardDone(1); } reshade::unregister_addon(m); } // at the end of the game Windows clears everything itself; the busy file stays, because a silent close looks just like this (see Guard)
    return TRUE;
}
