#include "app/app.h"
#include "app/panel.h"
#include "game_names.h"

void RatPadInput(int port, input::Pad& pad);  // pad_input.cpp: keyboard and scripted pad

// src/game/hooks.cpp
void InstallGamePatches();
extern bool g_skip_intro;

// src/game/recomp_menu.cpp
void InstallRecompMenu();
float SyncWidescreen();

// src/game/contrast.cpp
extern bool g_console_contrast;
void ApplyConsoleContrast();

static void WidescreenRow() {
    static const char* const kNames[] = {"AUTOMATIC", "ON", "OFF"};
    if (int step = app::panel::OptionRow("WIDESCREEN", kNames[app::g_widescreen < 3 ? app::g_widescreen : 0])) {
        app::g_widescreen = uint32_t(app::panel::Wrap(int(app::g_widescreen), step, 3));
        app::Save();
    }
}

static void ContrastRow() {
    if (!app::panel::OptionRow("CONSOLE CONTRAST", g_console_contrast ? "ON" : "OFF")) return;
    g_console_contrast = !g_console_contrast;
    ApplyConsoleContrast();
    app::Save();
}

static void Init() {
    InstallGamePatches();
    InstallRecompMenu();
    ApplyConsoleContrast();
    app::panel::AddRows({"ANISOTROPIC FILTERING", ContrastRow, [] {
                             g_console_contrast = false;
                             ApplyConsoleContrast();
                         }});
    app::panel::AddRows({"RESOLUTION", WidescreenRow, [] { app::g_widescreen = 0; }});
    app::panel::AddRows({"PAUSE ON FOCUS LOSS",
                         [] {
                             if (!app::panel::OptionRow("SKIP INTRO VIDEOS", g_skip_intro ? "ON" : "OFF")) return;
                             g_skip_intro = !g_skip_intro;
                             app::Save();
                         },
                         [] { g_skip_intro = true; }});
}

// what the runtime asks of the game; strings must be set, hooks may stay null
// GAME_TITLE, GAME_EXE and GAME_XBE come from config/game.toml, L"" makes them wide
const app::GameInfo app::kGame = {
    .title = L"" GAME_TITLE " - XBE Recomp",        // window and splash
    .short_title = L"" GAME_TITLE " - XBE Recomp",  // message boxes
    .name = L"" GAME_EXE,                 // window classes, crash dumps, handover event
    .log = GAME_EXE,                      // log file prefix
    .settings = "settings.toml",          // settings file beside the exe
    .splash = L"splash",                  // optional splash.png or splash.bmp beside the exe
    .missing = L"Put the game in the assets folder: its disc image (.iso), or " GAME_XBE " with its folders beside it.",
    .images = {{GAME_XBE, GAME_EXE}},     // each recompiled xbe and its exe, for title launches
    .options = {{"skip_intro", &g_skip_intro, nullptr}, {"widescreen", nullptr, &app::g_widescreen},
                {"console_contrast", &g_console_contrast, nullptr}},  // game settings kept in the settings file
    .load = nullptr,                      // reads more from the settings file's toml::table
    .save = nullptr,                      // writes more into it
    .init = Init,                      // after the settings load, before the window and boot
    .loaded = nullptr,                    // image in memory, before its entry point runs
    .window = nullptr,                    // the game window is up
    .message = app::panel::Message,       // window messages first; true takes one
    .ui = app::panel::Draw,               // ImGui drawing each frame, the settings panel on F10
    .pad = RatPadInput,                   // changes a polled pad
    .rumble = nullptr,                    // changes a rumble before it is set
    .frame_aspect = SyncWidescreen,       // the shape the game draws for, 16:9 or 4:3
    .font = nullptr,                      // reads a .ttf from the game's files for the F10 panel
    .picture_font = nullptr,              // or its letters as a picture
    .title_frame_rate = false,            // the game steps by the time each frame took (0x1C2790), so the player picks the cap
    .keyboard = true,                    // src feeds it the keyboard and mouse, INPUT DEVICES offers them
};
