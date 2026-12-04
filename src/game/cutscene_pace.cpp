// The in-engine cutscenes run at the console's 30 frames a second.
//
// The game asks the XDK for a new frame every second vertical blank (present interval 0x80000002: 30 a second on the
// console); no 5849 layout gives the runtime that interval, so the port draws at the fps cap (60) and the game's
// simulation follows the clock. The scripted scenes were made at 30 and some sit on its steps: in the Junkyard (issue
// 8) the script places 50 on the ground after his jump from the metro cart with his physics body about 4.4 m above
// him. The fall state (0x69910) adds gravity to the body's speed each frame and the landing kills him below -17 m/s
// (0x2BED04, through 0x19C90 for all his health and armour). At 30 a second the body reaches the ground after 23 frames
// at -16.33 m/s; at 60 after 49 frames at -17.31 m/s, and he dies in the cutscene.
//
// So while the scripts' cinematicMode (0x32FAD8, set by 0xC7190) is on, each frame the game shows (0x120670, its frame
// count and Swap) lasts a 30th of a second, as on the console; play keeps the fps cap.
#include <chrono>
#include <cstdint>
#include <thread>

#include "app/app.h"
#include "kernel/kernel.h"
#include "xdk/hle.h"

namespace {
constexpr uint32_t kCinematicMode = 0x32FAD8;  // byte
}

// the game's frame shown: its count, then Swap(0)
X86_EXTERN_FUNC(__imp__sub_00120670);
X86_FUNC(sub_00120670) {
    __imp__sub_00120670(ctx, base);
    using clock = std::chrono::steady_clock;
    static clock::time_point next = clock::now();
    const auto now = clock::now();
    const uint32_t cap = app::Get().fps_cap;
    if (!kernel::G<uint8_t>(kCinematicMode) || (cap && cap <= 30)) {
        next = now;
        return;
    }
    constexpr auto period = std::chrono::nanoseconds(1000000000ull / 30);
    next += period;
    if (next < now - period) next = now;  // a long frame (a load): no catching up
    while (clock::now() + std::chrono::milliseconds(2) < next) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    while (clock::now() < next) std::this_thread::yield();
}
