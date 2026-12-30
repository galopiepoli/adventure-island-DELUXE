#pragma once
#include <cstdint>

namespace deluxe {
// gsKit uses MODULATE. Each channel is texture * vertex / 128, and
// the GS blends at alpha / 128. SDL passes ImGui's RGBA bytes verbatim.
// Textures here use 0..255 for alpha, including the white font texel.
constexpr std::uint32_t gsTint(std::uint32_t rgba) {
    const auto rgb = ((rgba >> 1) & 0x007f7f7fu) + (rgba & 0x00010101u);
    return rgb | ((((rgba >> 24) + 2) / 4) << 24);
}
} // namespace deluxe
