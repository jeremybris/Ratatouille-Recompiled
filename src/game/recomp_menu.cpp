// RECOMP SETTINGS in the game's own Options menu: the settings of the F10 panel on a page of the cook book.
//
// The game's menus are text, Resrce.tsc: a MENUDialog for each page, a MENUButton for each thing on it. The program has a
// class for each page and a table of the buttons it knows. OPTIONSVIDEO, the TV shape and screen position of the PS2 and
// GameCube versions, is still in the program and hidden on the Xbox: it is this page now, its script and functions replaced.
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "app/app.h"
#include "app/panel.h"
#include "core/log.h"
#include "kernel/kernel.h"
#include "kernel/memory.h"
#include "xdk/hle.h"

namespace {

using kernel::CallGuest;
using kernel::R32;
using kernel::W32;

constexpr char kTitle[] = "Recomp Settings";

// ---- The game's menus ------------------------------------------------------------------------------------------------

constexpr uint32_t kGame = 0x32AE90;     // the game's main object

constexpr uint32_t kTvShape = 0x1A0;     // in it, 4:3 or 16:9 as 0 or 1
constexpr uint32_t kAspect = 0x32C0A0;   // the shape the game draws for, a float

constexpr uint32_t kDialogNames = 0x328750;   // the hashes of the pages' names
constexpr uint32_t kButtonPages = 0x328930;   // for each button id, the hash of its page's name
constexpr uint32_t kButtonNames = 0x329550;   // and of its own
constexpr uint32_t kVideoPage = 49;           // OPTIONSVIDEO in kDialogNames
constexpr uint32_t kOptionsMainVideo = 0x213, kVideoTitle = 0x228, kPauseQuit = 0x1AA;  // button ids

// a button
constexpr uint32_t kSelected = 0xB3, kTextId = 0x104, kTextId2 = 0x108, kText = 0x10C;

// what the pad did in a menu this frame
enum Action : uint32_t { kRight = 3, kLeft = 5, kAccept = 6 };

uint32_t This(X86Context& ctx, uint32_t fn, uint32_t self, std::initializer_list<uint32_t> args) {
    uint32_t ecx = ctx.ecx;
    ctx.ecx = self;
    uint32_t result = CallGuest(ctx, fn, args);
    ctx.ecx = ecx;
    return result;
}

uint32_t Button(X86Context& ctx, uint32_t page, uint32_t id) { return This(ctx, 0x13FFE0, page, {id}); }
void Hide(X86Context& ctx, uint32_t button, bool hide) { This(ctx, 0x13D010, button, {hide}); }
void Focus(X86Context& ctx, uint32_t page, uint32_t button) { This(ctx, 0x1403E0, page, {button}); }
void PlaySound(X86Context& ctx, uint32_t page, uint32_t action) { This(ctx, 0x1405E0, page, {action}); }
bool Did(X86Context& ctx, uint32_t page, uint32_t action) { return uint8_t(This(ctx, 0x13FE40, page, {action, 0})) != 0; }

uint32_t GuestString(const std::string& s) {
    constexpr uint32_t kSize = 256;
    static const uint32_t at = mem::AllocSystem(kSize);
    size_t n = std::min<size_t>(s.size(), kSize - 1);
    std::memcpy(kernel::g_base + at, s.data(), n);
    kernel::g_base[at + n] = 0;
    return at;
}

// a text of our own in place of one of the game's numbered ones; the button copies it
void SetText(X86Context& ctx, uint32_t button, const std::string& s) {
    if (!button) return;
    uint32_t now = R32(button + kText);
    if (now && s == reinterpret_cast<const char*>(kernel::g_base + now)) return;
    W32(button + kTextId, ~0u);
    W32(button + kTextId2, ~0u);
    This(ctx, 0x13CF50, button, {GuestString(s)});
}

// ---- The page --------------------------------------------------------------------------------------------------------

// Rows of a name on the left page and its value on the right one. The first row goes through the sections of the settings
constexpr uint32_t kRows = 10;
// Button ids for them: each was the BITMAPMENU of a page whose script has none, so no button uses it
constexpr std::array<uint32_t, kRows> kLabels{0x35, 0x45, 0x49, 0x52, 0x5C, 0x70, 0x84, 0x98, 0xA0, 0xCF};
constexpr std::array<uint32_t, kRows> kValues{0xD7, 0xED, 0xFC, 0x10E, 0x1A3, 0x1CD, 0x1F4, 0x1FB, 0x20F, 0x21B};

std::string LabelName(uint32_t row) { return "RECOMPLABEL" + std::to_string(row); }
std::string ValueName(uint32_t row) { return "RECOMPVALUE" + std::to_string(row); }

// before the game reads its menus: the buttons above belong to this page, under their new names
void AddButtons(X86Context& ctx) {
    static bool done = false;
    if (done) return;
    done = true;
    uint32_t page = R32(kDialogNames + kVideoPage * 4);
    auto add = [&](uint32_t id, const std::string& name) {
        W32(kButtonPages + id * 4, page);
        W32(kButtonNames + id * 4, CallGuest(ctx, 0x193010, {GuestString(name), 0}));  // the hash of a name
    };
    for (uint32_t i = 0; i < kRows; i++) {
        add(kLabels[i], LabelName(i));
        add(kValues[i], ValueName(i));
    }
}

// "RENDER RESOLUTION" as the game writes its own menus, "Render Resolution"
std::string TitleCase(const std::string& s) {
    static constexpr const char* kKept[] = {"HDR", "MSAA", "FPS", "PNG", "DDS"};
    std::string out;
    for (size_t at = 0; at < s.size();) {
        size_t end = std::min(s.find_first_of(" (:", at), s.size() - 1) + 1;
        std::string word = s.substr(at, end - at);
        std::string bare = word.substr(0, word.find_last_not_of(" (:") + 1);
        bool kept = std::any_of(std::begin(kKept), std::end(kKept), [&](const char* k) { return bare == k; });
        bool upper = std::none_of(word.begin(), word.end(), [](char c) { return c >= 'a' && c <= 'z'; });
        for (size_t i = 1; i < word.size() && upper && !kept; i++) {
            if (word[i] >= 'A' && word[i] <= 'Z' && !(word[i - 1] >= '0' && word[i - 1] <= '9')) word[i] = char(word[i] + 32);
        }
        if (bare == "DIRECTX") word.replace(0, 7, "DirectX");
        out += word;
        at = end;
    }
    return out;
}

struct Page {
    std::vector<app::panel::MenuRow> rows;  // of the section shown
    std::vector<std::string> sections;
    uint32_t section = 0;
    uint32_t frames = 0;

    void Read() {
        std::vector<app::panel::MenuRow> all = app::panel::SettingsRows();
        sections.clear();
        for (const auto& r : all) {
            if (std::find(sections.begin(), sections.end(), r.section) == sections.end()) sections.push_back(r.section);
        }
        if (section >= sections.size()) section = 0;
        rows.clear();
        for (const auto& r : all) {
            if (r.section == sections[section] && rows.size() < kRows - 1) rows.push_back(r);
        }
    }
    uint32_t Count() const { return uint32_t(rows.size()) + 1; }
    std::string Label(uint32_t row) const { return row ? TitleCase(rows[row - 1].label) : "Page"; }
    std::string Value(uint32_t row) const {
        if (!row) return TitleCase(sections[section]) + "  " + std::to_string(section + 1) + "/" + std::to_string(sections.size());
        return rows[row - 1].greyed ? "Not available" : TitleCase(rows[row - 1].value);
    }
    void Step(uint32_t row, int step) {
        if (!row) section = uint32_t(app::panel::Wrap(int(section), step, int(sections.size())));
        else if (!rows[row - 1].greyed) app::panel::StepSettingsRow(rows[row - 1].label, step);
    }
};
Page g_page;

uint32_t SelectedRow(X86Context& ctx, uint32_t page) {
    for (uint32_t i = 0; i < kRows; i++) {
        uint32_t b = Button(ctx, page, kLabels[i]);
        if (b && kernel::g_base[b + kSelected]) return i;
    }
    return kRows;
}

void Show(X86Context& ctx, uint32_t page) {
    g_page.Read();
    for (uint32_t i = 0; i < kRows; i++) {
        uint32_t label = Button(ctx, page, kLabels[i]), value = Button(ctx, page, kValues[i]);
        if (!label || !value) continue;
        bool used = i < g_page.Count();
        Hide(ctx, label, !used);
        Hide(ctx, value, !used);
        if (!used) continue;
        SetText(ctx, label, g_page.Label(i));
        SetText(ctx, value, g_page.Value(i));
    }
}

// ---- The menu script -------------------------------------------------------------------------------------------------

std::string Number(double v) {
    char s[16];
    std::snprintf(s, sizeof(s), "%.4f", v);
    return s;
}

std::string PageScript() {
    std::string s =
        "MENUDialog OPTIONSVIDEO\t0.1  0.085  0.78  0.9\r\n"
        "\tMENUButton\tTMENU\t0.02\t0.02\t0.46\t0.12\r\n"
        "\tMENUButtonBox\tbox_title\r\n"
        "\tMENUButtonText\t231\ttext_menuTitle\tALIGN_CENTER\r\n";
    for (uint32_t i = 0; i < kRows; i++) {
        std::string y = Number(0.150 + 0.069 * i) + "\t";
        s += "\tMENUButton\t" + LabelName(i) + "\t0.03\t" + y + "0.45\t0.066\r\n"
             "\tMENUButtonSelectable\r\n"
             "\tMENUButtonText\t231\ttext_shop_min\tALIGN_LEFT\r\n";
    }
    for (uint32_t i = 0; i < kRows; i++) {
        std::string y = Number(0.150 + 0.069 * i) + "\t";
        s += "\tMENUButton\t" + ValueName(i) + "\t0.52\t" + y + "0.45\t0.066\r\n"
             "\tMENUButtonText\t231\ttext_shop_min\tALIGN_CENTER\r\n";
    }
    s += "\tMENUButton\tVALIDOK\t0\t0.88\t0.5\t0.05\r\n"
         "\tMENUButtonText\t258\ttext_small\tALIGN_CENTER\r\n"
         "\tMENUButton\tBACK\t0.5\t0.88\t0.5\t0.05\r\n"
         "\tMENUButtonText\t211\ttext_small\tALIGN_CENTER\r\n"
         "EndMENUDialog";
    return s;
}

// Quit on the main menu is there for PC and Mac alone
bool AddMainQuit(std::string& text) {
    size_t page = text.find("MENUDialog\tMAINMENUFIRST");
    size_t button = page == std::string::npos ? page : text.find("MENUButton\tQUIT\t", page);
    size_t platform = button == std::string::npos ? button : text.rfind("PC MAC", button);
    if (platform == std::string::npos || platform < page || button - platform > 32) return false;
    text.replace(platform, 6, "PC MAC XBOX");
    return true;
}

// Quit to Desktop on the pause menu, under Quit Game, which goes to the main menu: the button of the PS2 demo. The
// lines above move up to make room
bool AddPauseQuit(std::string& text) {
    size_t page = text.find("MENUDialog\tPAUSEMAIN");
    size_t demo = page == std::string::npos ? page : text.find("INTERFACE_DEMO_PS2", page);
    size_t platform = demo == std::string::npos ? demo : text.rfind("MENUPlatform", demo);
    if (platform == std::string::npos || platform < page) return false;
    std::string part = text.substr(page, platform - page);
    static constexpr const char* kLines[][3] = {{"BACKGAME", "0.3", "0.25"}, {"STATUSINFOS", "0.4", "0.35"},
                                                {"OPTIONS", "0.5", "0.45"}, {"BACKMAIN", "0.6", "0.55"}};
    for (const auto& [name, from, to] : kLines) {
        size_t at = part.find(std::string("MENUButton\t") + name);
        size_t x = at == std::string::npos ? at : part.find("0.01", at);
        size_t y = x == std::string::npos ? x : part.find_first_not_of("\t ", x + 4);
        if (y == std::string::npos || part.compare(y, std::strlen(from), from) != 0) return false;
        part.replace(y, std::strlen(from), to);
    }
    part += "MENUButton\tQUITPS2DEMO\t0.01\t0.65\t0.48\t0.09\r\n"
            "\tMENUButtonSelectable\r\n"
            "\tMENUButtonText\t203\ttext_normal\tALIGN_CENTER\r\n\t";
    text.replace(page, platform - page, part);
    return true;
}

// The Options page's VIDEO button is for PS2 and GC alone; the page behind it is ours
bool ChangeMenus(std::vector<uint8_t>& data) {
    std::string text(data.begin(), data.end());
    if (!AddMainQuit(text)) LOGE("Resrce.tsc: no place for Quit on the main menu");
    if (!AddPauseQuit(text)) LOGE("Resrce.tsc: no place for Quit to Desktop on the pause menu");
    size_t button = text.find("MENUButton\tVIDEO\t\t0.05\t\t0.55");
    size_t platform = button == std::string::npos ? button : text.rfind("PS2 GC", button);
    size_t page = text.find("MENUDialog OPTIONSVIDEO");
    size_t end = page == std::string::npos ? page : text.find("EndMENUDialog", page);
    if (platform == std::string::npos || button - platform > 32 || end == std::string::npos || end < button) {
        LOGE("Resrce.tsc is not the one the recomp menu knows: the Options menu stays the game's");
        data.assign(text.begin(), text.end());
        return true;
    }
    text.replace(page, end + std::strlen("EndMENUDialog") - page, PageScript());
    text.replace(platform, 6, "PS2 GC XBOX");
    data.assign(text.begin(), text.end());
    return true;
}

}  // namespace

void InstallRecompMenu() { kernel::PatchGameFile("Resrce.tsc", ChangeMenus); }

// ---- The game's functions --------------------------------------------------------------------------------------------

// the script command MENUDialog
X86_EXTERN_FUNC(__imp__sub_0014ACF0);
X86_FUNC(sub_0014ACF0) {
    AddButtons(ctx);
    __imp__sub_0014ACF0(ctx, base);
}

// OPTIONSMAIN opens
X86_EXTERN_FUNC(__imp__sub_00151B80);
X86_FUNC(sub_00151B80) {
    uint32_t page = ctx.ecx;
    __imp__sub_00151B80(ctx, base);
    SetText(ctx, Button(ctx, page, kOptionsMainVideo), kTitle);
}

// OPTIONSVIDEO opens
X86_FUNC(sub_00151D20) {
    uint32_t page = ctx.ecx;
    This(ctx, 0x15DA90, page, {});
    SetText(ctx, Button(ctx, page, kVideoTitle), kTitle);
    g_page.section = g_page.frames = 0;
    Show(ctx, page);
    kernel::Return(ctx, 0, 0);
}

// its first selected button
X86_FUNC(sub_00151D60) {
    (void)base;
    uint32_t page = ctx.ecx;
    if (uint32_t first = Button(ctx, page, kLabels[0])) Focus(ctx, page, first);
    kernel::Return(ctx, 0, 0);
}

// each frame it is open, after the base class moved the selection
X86_FUNC(sub_00152AF0) {
    (void)base;
    uint32_t page = ctx.ecx;
    uint32_t row = SelectedRow(ctx, page);
    int step = Did(ctx, page, kLeft) ? -1 : Did(ctx, page, kRight) || Did(ctx, page, kAccept) ? 1 : 0;
    bool stepped = step && row < g_page.Count();
    if (stepped) {
        PlaySound(ctx, page, kAccept);
        g_page.Step(row, step);
    }
    // now and then on its own: the F10 panel can change a setting too
    if (stepped || ++g_page.frames % 30 == 0) Show(ctx, page);
    kernel::Return(ctx, 0, 0);
}

// It kept the PS2 settings on opening and put them back on B. These are saved as they change
X86_FUNC(sub_00151CE0) {
    (void)base;
    kernel::Return(ctx, 0, 0);
}
X86_FUNC(sub_00151950) {
    (void)base;
    kernel::Return(ctx, 0, 0);
}

// ---- Quit ------------------------------------------------------------------------------------------------------------
// The main menu's button asks "Do you really want to quit?" by itself. Yes runs the script command `exit`, which the
// game does not have on the Xbox

constexpr uint32_t kQuitYes = 0x159360;

X86_FUNC(sub_00159360) {
    (void)base;
    LOGR("quit from the menu");
    app::Quit();
    kernel::Return(ctx, 0, 0);
}

// the pause menu opens
X86_EXTERN_FUNC(__imp__sub_001612F0);
X86_FUNC(sub_001612F0) {
    uint32_t page = ctx.ecx;
    __imp__sub_001612F0(ctx, base);
    SetText(ctx, Button(ctx, page, kPauseQuit), "Quit to Desktop");
}

// its PS2 demo button was pressed: the same question as for Quit Game, which warns about unsaved progress
X86_FUNC(sub_0015ED80) {
    (void)base;
    uint32_t page = ctx.ecx;
    constexpr uint32_t kSize = 0x15C, kCallback = 0x10, kTextNumber = 0x150, kLoseProgress = 263;
    static const uint32_t box = mem::AllocSystem(kSize);
    std::memset(kernel::g_base + box, 0, kSize);
    This(ctx, 0x142330, box, {});   // defaults
    This(ctx, 0x13FE80, box, {1});  // Yes and No
    W32(box + kCallback, kQuitYes);
    for (uint32_t i = 4; i <= 12; i += 4) W32(box + kCallback + i, 0);
    W32(box + kTextNumber, kLoseProgress);
    This(ctx, 0x140610, page, {box});  // shows it, copied
    kernel::Return(ctx, 0, 0);
}

// ---- Widescreen ------------------------------------------------------------------------------------------------------
// The game has a 16:9 mode of its own. It asks the console for the TV's shape once, at the start, and a profile brings the
// one it was saved with; both give way to the WIDESCREEN setting.

// the options' SetTvShape(shape)
X86_EXTERN_FUNC(__imp__sub_000ED2F0);
X86_FUNC(sub_000ED2F0) {
    W32(ctx.esp + 4, app::Widescreen());
    __imp__sub_000ED2F0(ctx, base);
}

// GameInfo::frame_aspect: the title's thread, once a frame
float SyncWidescreen() {
    bool wide = app::Widescreen();
    float aspect = wide ? 16.0f / 9.0f : 4.0f / 3.0f;
    kernel::G<float>(kAspect) = aspect;
    if (uint32_t game = R32(kGame)) W32(game + kTvShape, wide);
    return aspect;
}
