// Hooks for default.xbe. A strong definition replaces the recompiled function at that address.
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "app/app.h"
#include "core/diag.h"
#include "core/log.h"
#include "kernel/kernel.h"
#include "kernel/memory.h"
#include "xdk/d3d8.h"
#include "xdk/hle.h"

bool g_skip_intro = true;  // settings.toml: skip_intro, the logos and the story's opening movie

namespace {

// User.tsc is the script the game starts with. Its last step opens the main menu's level; a test starts in another one:
// RAT_LEVEL="MB P_REMY", a level and its character as Menu.tsc's AddLevelMenu lines name them, or a whole command as the game
// itself gives it: "PlayLevelMulti MultiBAL P_REMY P_CELI_M", "PlayLevel MG_POTA P_L_POTA NONE MISSION_CUTTINGPOTATOES1"
bool StartInLevel(std::vector<uint8_t>& data) {
    const char* level = std::getenv("RAT_LEVEL");
    if (!level || !*level) return false;
    static const std::string kMenu = "PlayLevel\tMenu02";
    std::string text(data.begin(), data.end());
    size_t at = text.find(kMenu);
    if (at == std::string::npos) {
        LOGE("RAT_LEVEL: User.tsc has no \"PlayLevel Menu02\"");
        return false;
    }
    text.replace(at, kMenu.size(), (std::strncmp(level, "PlayLevel", 9) ? "PlayLevel " : "") + std::string(level));
    LOGR("RAT_LEVEL: starting in %s", level);
    data.assign(text.begin(), text.end());
    return true;
}

// Init.tsc plays the five logo videos, about 55 seconds, with one line each
bool SkipLogos(std::vector<uint8_t>& data) {
    if (!g_skip_intro) return false;
    static const std::string kPlay = "ChoosePlayMovie";
    std::string text(data.begin(), data.end());
    bool changed = false;
    // a comment in place of the command, the same length
    for (size_t at = 0; (at = text.find(kPlay, at)) != std::string::npos; at += kPlay.size()) {
        text.replace(at, 2, "//");
        changed = true;
    }
    data.assign(text.begin(), text.end());
    return changed;
}

// ChoosePlayMovie's words, in the script reader at [0x32AE7C]: their count and pointers to them, the command itself first
constexpr uint32_t kReader = 0x32AE7C, kWordCount = 0x67C4, kWords = 0x67C8;

std::string CommandWord(uint8_t* base, uint32_t index) {
    uint32_t reader = X86_MEM32(kReader);
    if (index >= X86_MEM32(reader + kWordCount)) return {};
    return reinterpret_cast<const char*>(base + X86_MEM32(reader + kWords + index * 4));
}

}  // namespace

// The script command every video goes through. 01INT is the story's opening, which a new game plays before its first level.
// Left out, the command answers false, as it does by itself when the game's own "Disable Movie" is on. The movies in the
// extras menu come with a second word, FALSE, and always play.
X86_EXTERN_FUNC(__imp__sub_000E93C0);
X86_FUNC(sub_000E93C0) {
    std::string movie = CommandWord(base, 1), option = CommandWord(base, 2);
    for (char& c : movie) c = c >= 'a' && c <= 'z' ? char(c - 32) : c;
    bool skip = g_skip_intro && option.empty() && movie == "01INT";
    LOGI("movie: %s%s%s%s", movie.c_str(), option.empty() ? "" : " ", option.c_str(), skip ? ", skipped" : "");
    if (!skip) return __imp__sub_000E93C0(ctx, base);
    ctx.eax &= 0xFFFFFF00u;
    ctx.esp += 4;
}

// The main loop sleeps 2 ms after each pass, for the console's other threads. They have processors of their own here, and
// on a busy PC the thread came back up to 50 ms late. It still sleeps after a pass that showed no frame, and where nothing
// else limits the frame rate: the game's shortest step is 1/600 s, past that it would run too fast.
X86_EXTERN_FUNC(__imp__sub_00172090);
X86_FUNC(sub_00172090) {
    static uint32_t shown = 0;
    static int64_t last = 0;
    const uint32_t frames = d3d::Frames();
    const int64_t now = d3d::FrameNs();
    const bool wait = frames == shown || now - last < 1000000000 / 600 || (!app::Get().fps_cap && !app::Get().vsync);
    shown = frames;
    last = now;
    if (wait) return __imp__sub_00172090(ctx, base);
    ctx.eax = (ctx.eax & 0xFFFFFF00u) | X86_MEM8(0x32AF00);  // the game is to end
    ctx.esp += 4;
}

// The frame step: the game reads its clock in the middle of a pass, so the work before it, never twice the same, went into
// the step and showed as uneven movement. The time between two frames as they were paced takes its place when the two
// agree roughly; other steps (a fixed one, the first after a pause) stay the game's own.
X86_EXTERN_FUNC(__imp__sub_001C2790);
X86_FUNC(sub_001C2790) {
    static int64_t last = 0;
    const uint32_t core = ctx.ecx;
    __imp__sub_001C2790(ctx, base);
    const int64_t now = d3d::FrameNs(), was = last;
    last = now;
    struct Note {  // perf diagnostic: how much each step differs from the one before
        X86Context& ctx;
        ~Note() {
            static double before = 0, change = 0, sum = 0;
            static int n = 0;
            if (!diag::Perf()) return;
            const double step = X87_ST(0) * 1000;
            change += std::fabs(step - before);
            sum += before = step;
            if (++n < 120) return;
            LOGR("perf: step %.2f ms, changes by %.2f ms from frame to frame", sum / n, change / n);
            change = sum = n = 0;
        }
    } note{ctx};
    constexpr double kLeast = 1.0 / 600, kMost = 1.0 / 15, kAgree = 0.012;  // the game's own limits
    const double step = double(now - was) * 1e-9 * X86_MEMF32(core + 0x9C);  // the game's speed factor
    if (!was || step < kLeast || step > kMost || std::fabs(step - X87_ST(0)) > kAgree) return;
    X87_ST(0) = double(float(step));
}

// GameInfo::init, before the game starts
void InstallGamePatches() {
    kernel::PatchGameFile("User.tsc", StartInLevel);
    kernel::PatchGameFile("Init.tsc", SkipLogos);
}
