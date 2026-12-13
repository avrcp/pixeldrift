#pragma once
#include <cstdint>

namespace drift {
inline constexpr int SectWidth = 1280;
inline constexpr int SectHeight = 800;
inline constexpr int PortraitSize = 416;
inline constexpr int ChibiSize = 78;

// dest must contain SectWidth * SectHeight pixels (0x00RRGGBB).
bool loadSect(std::uint32_t* dest);
// Premultiplied BGRA pixels; nullptr if the embedded image cannot be decoded.
const std::uint32_t* portrait();
const std::uint32_t* chibi();
}
