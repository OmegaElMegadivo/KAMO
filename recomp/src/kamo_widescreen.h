#pragma once
// True 16:9 widescreen for single player (issue #18): a 284x160 view whose margins show the room's
// own tiles, read from the room tilemaps the game already keeps in memory. Presentation only: the
// guest never sees the wider view, and every scene that is not a verified room is pillarboxed.

#include <cstdint>

namespace gbarecomp {
struct RunOptions;
}

namespace kamo {

// The widest view KAMO offers: 16:9 at the GBA's 160 lines.
inline constexpr std::uint16_t kWidescreenWidth = 284;

// Lets the game run wider than 240 (up to kWidescreenWidth) when --view-width asks for it, and
// installs the Kirby view policy. Never for netplay: every peer must see the same native view.
void configure_widescreen(gbarecomp::RunOptions& options);

}  // namespace kamo
