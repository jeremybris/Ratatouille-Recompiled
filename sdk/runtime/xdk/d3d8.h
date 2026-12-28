#pragma once
#include <atomic>
#include <mutex>

#include "gpu/state.h"

namespace d3d {

gpu::State& State();
std::recursive_mutex& Lock();
// n values for the render hooks' Command, reached in order with the draws made before and after
void Post(uint32_t id, const float* p = nullptr, uint32_t n = 0);

// local change (SWAT port): draws the primitives a title has pushed itself so far, for a hook after its own end command:
// the states it sets next are not theirs
void RunPushed();
// local change (SWAT port): deletes the shader whose object is at this address, for a title whose inlined DeleteVertexShader
// and DeletePixelShader hand the object to XMemFree themselves; false when it is no shader of the host's
bool FreeShader(uint32_t object);
// local change (Ratatouille port): a gamma ramp shown in place of the title's, 256 bytes each of red, green and blue that
// stay valid; null for the title's own. It may change while playing, the next frame shows it
extern std::atomic<const uint8_t*> g_ramp_override;
// local change (Ratatouille port): frames presented so far, and the guest time (kernel::GuestNs) the last one was let go,
// after the frame rate cap's and the screen's waits
uint32_t Frames();
int64_t FrameNs();
}  // namespace d3d
