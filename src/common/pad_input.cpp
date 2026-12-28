// Keyboard as a controller, and a scripted pad for unattended testing.
//
// Keyboard (only while the game window has the focus; merged with a real controller on the same port):
//   W A S D left stick, arrows D-pad, I J K L right stick, Space or Enter A, Backspace or left Shift B, E X, Q Y,
//   F black, G white, left Ctrl left trigger, R right trigger, Esc or P START, Tab BACK, Z X the stick clicks
//
// Script: set RAT_INPUT_SCRIPT to a text file of lines "<from seconds> <to seconds> <NAME>", times counted from the
// first poll. Names: UP DOWN LEFT RIGHT START BACK LTHUMB RTHUMB A B X Y BLACK WHITE LT RT LS_UP LS_DOWN LS_LEFT LS_RIGHT
// RS_UP RS_DOWN RS_LEFT RS_RIGHT, with 2: before a name for the second controller. Lines starting with # are skipped.
// The script works without the window focus.
#ifdef _WIN32
#include <windows.h>
#endif

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "app/app.h"
#include "app/panel.h"
#include "core/input.h"
#include "core/log.h"


namespace {

enum : uint16_t { kUp = 1, kDown = 2, kLeft = 4, kRight = 8, kStart = 16, kBack = 32, kLThumb = 64, kRThumb = 128 };
enum { kA, kB, kX, kY, kBlack, kWhite, kLT, kRT };

struct Step {
    double from, to;
    uint16_t buttons;
    int analog;  // index, -1 none
    int lx, ly;  // -1, 0, 1
    int rx = 0, ry = 0;
    int port = 0;
};

std::vector<Step> g_script;
bool g_script_loaded = false;
std::chrono::steady_clock::time_point g_start;

void LoadScript() {
    g_script_loaded = true;
    g_start = std::chrono::steady_clock::now();
    if (const char* t0 = std::getenv("RAT_INPUT_T0"); t0 && *t0) {
        using namespace std::chrono;
        auto since = system_clock::now().time_since_epoch() - milliseconds(std::atoll(t0));
        g_start -= duration_cast<steady_clock::duration>(since);
    }
    const char* path = std::getenv("RAT_INPUT_SCRIPT");
    if (!path || !*path) return;
    FILE* f = std::fopen(path, "r");
    if (!f) {
        LOGE("input script: cannot open %s", path);
        return;
    }
    static const struct {
        const char* name;
        uint16_t buttons;
        int analog, lx, ly;
    } kNames[] = {{"UP", kUp, -1, 0, 0},        {"DOWN", kDown, -1, 0, 0},     {"LEFT", kLeft, -1, 0, 0},
                  {"RIGHT", kRight, -1, 0, 0},  {"START", kStart, -1, 0, 0},   {"BACK", kBack, -1, 0, 0},
                  {"LTHUMB", kLThumb, -1, 0, 0}, {"RTHUMB", kRThumb, -1, 0, 0}, {"A", 0, kA, 0, 0},
                  {"B", 0, kB, 0, 0},           {"X", 0, kX, 0, 0},            {"Y", 0, kY, 0, 0},
                  {"BLACK", 0, kBlack, 0, 0},   {"WHITE", 0, kWhite, 0, 0},    {"LT", 0, kLT, 0, 0},
                  {"RT", 0, kRT, 0, 0},         {"LS_UP", 0, -1, 0, 1},        {"LS_DOWN", 0, -1, 0, -1},
                  {"LS_LEFT", 0, -1, -1, 0},    {"LS_RIGHT", 0, -1, 1, 0}};
    static const struct {
        const char* name;
        int rx, ry;
    } kRight[] = {{"RS_UP", 0, 1}, {"RS_DOWN", 0, -1}, {"RS_LEFT", -1, 0}, {"RS_RIGHT", 1, 0}};
    char line[128], name[32];
    while (std::fgets(line, sizeof(line), f)) {
        double from, to;
        if (line[0] == '#' || std::sscanf(line, "%lf %lf %31s", &from, &to, name) != 3) continue;
        int port = 0;
        if (name[0] == '2' && name[1] == ':') port = 1, std::memmove(name, name + 2, std::strlen(name) - 1);
        const size_t before = g_script.size();
        for (auto& n : kNames)
            if (!std::strcmp(n.name, name)) g_script.push_back({from, to, n.buttons, n.analog, n.lx, n.ly});
        for (auto& n : kRight)
            if (!std::strcmp(n.name, name)) g_script.push_back({from, to, 0, -1, 0, 0, n.rx, n.ry});
        for (size_t i = before; i < g_script.size(); ++i) g_script[i].port = port;
    }
    std::fclose(f);
    LOGR("input script: %zu steps from %s", g_script.size(), path);
}

#ifdef _WIN32
bool Key(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

bool Focused() {
    DWORD pid = 0;
    HWND fg = GetForegroundWindow();
    return fg && GetWindowThreadProcessId(fg, &pid) && pid == GetCurrentProcessId();
}
#else
// Linux: the runtime's window keeps the keys by their Windows codes, and holds none without the keyboard focus
enum { VK_LBUTTON = 0x01, VK_RBUTTON = 0x02, VK_MBUTTON = 0x04, VK_BACK = 0x08, VK_TAB = 0x09, VK_RETURN = 0x0D,
       VK_ESCAPE = 0x1B, VK_LSHIFT = 0xA0, VK_LCONTROL = 0xA2, VK_SPACE = 0x20, VK_LEFT = 0x25, VK_UP = 0x26, VK_RIGHT = 0x27, VK_DOWN = 0x28 };

bool Key(int vk) { return app::KeyHeld(vk); }

bool Focused() { return true; }
#endif

int16_t Axis(int dir, int16_t current) { return dir > 0 ? 32767 : dir < 0 ? -32768 : current; }

// the script's steps for this port; a second controller is plugged in as soon as a step names it
void RunScript(int port, input::Pad& p) {
    if (!g_script_loaded) LoadScript();
    if (!g_script.empty()) {
        double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - g_start).count();
        for (Step& s : g_script) {
            if (s.port != port) continue;
            p.connected = true;
            if (t < s.from || t >= s.to) continue;
            p.buttons |= s.buttons;
            if (s.analog >= 0) p.analog[s.analog] = 0xFF;
            p.lx = Axis(s.lx, p.lx);
            p.ly = Axis(s.ly, p.ly);
            p.rx = Axis(s.rx, p.rx);
            p.ry = Axis(s.ry, p.ry);
        }
    }
}

}  // namespace

static void RunKeyboard(input::Pad& p) {
    if (!Focused()) return;
    struct Bind {
        int vk;
        uint16_t button;
        int analog;  // -1 for a button
    };
    static const Bind kKeys[] = {
        {VK_UP, kUp, -1},     {VK_DOWN, kDown, -1},     {VK_LEFT, kLeft, -1}, {VK_RIGHT, kRight, -1},
        {VK_ESCAPE, kStart, -1}, {'P', kStart, -1},     {VK_TAB, kBack, -1},  {'Z', kLThumb, -1},
        {'X', kRThumb, -1},   {VK_SPACE, 0, kA},        {VK_RETURN, 0, kA},   {VK_BACK, 0, kB},
        {VK_LSHIFT, 0, kB},   {'E', 0, kX},             {'Q', 0, kY},         {'F', 0, kBlack},
        {'G', 0, kWhite},     {VK_LCONTROL, 0, kLT},    {'R', 0, kRT}};
    for (const Bind& k : kKeys) {
        if (!Key(k.vk)) continue;
        p.buttons |= k.button;
        if (k.analog >= 0) p.analog[k.analog] = 0xFF;
    }
    p.ly = Axis(Key('W') - Key('S'), p.ly);
    p.lx = Axis(Key('D') - Key('A'), p.lx);
    p.ry = Axis(Key('I') - Key('K'), p.ry);
    p.rx = Axis(Key('L') - Key('J'), p.rx);
}

void RatPadInput(int port, input::Pad& p) {
    RunScript(port, p);
    if (port == app::KeyboardPort()) RunKeyboard(p);
    app::panel::Pad(port, p);  // F10, or BACK and START together: the settings take the buttons while they are open
}
