// CONSOLE CONTRAST: the picture through the gamma ramp of another Xbox game, Prince of Persia: The Sands of Time, whose
// port has an option of the same name (github.com/jeremybris/PrinceOfPersia-SoT-Recompiled). That game hands its ramp to
// Direct3D and its option only leaves it out. Ratatouille never sets one (its script commands SetGammaRamp, SetContrast and
// SetBrightness do nothing on the Xbox), so the ramp is made here as Prince of Persia's program makes it (0xD6B80).
#include <algorithm>
#include <array>
#include <cstdint>

#include "xdk/d3d8.h"

bool g_console_contrast = false;  // settings.toml: console_contrast. Off is this game's own picture

namespace {

std::array<uint8_t, 768> MakeRamp() {
    constexpr float kGain = 1.0811f, kBlack = 0.04188235476613045f;
    constexpr int kFoot = 20;  // the lowest levels run straight from 0 to the last of them
    std::array<uint8_t, 256> one{};
    for (int i = 0; i < 256; i++) {
        float v = (float(i) / 255.0f * kGain - kBlack) * 255.0f;
        one[i] = uint8_t(std::clamp(v, 0.0f, 255.0f));
    }
    const int last = one[kFoot - 1];
    for (int i = 0; i < kFoot; i++) one[i] = uint8_t(i * last / (kFoot - 1));
    std::array<uint8_t, 768> ramp{};  // red, green and blue alike
    for (int i = 0; i < 768; i++) ramp[i] = one[i & 255];
    return ramp;
}

}  // namespace

// at the start and at each change of the setting; the next frame shows it
void ApplyConsoleContrast() {
    static const std::array<uint8_t, 768> ramp = MakeRamp();
    d3d::g_ramp_override = g_console_contrast ? ramp.data() : nullptr;
}
