#pragma once
#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

namespace spatialui::tensor::image {
using Id = std::uint32_t;
enum class Fit : std::uint32_t { stretch, contain, cover };
inline constexpr unsigned maxImages = 32, maxEdge = 2048;
inline constexpr std::size_t maxPixels = 4u * 1024u * 1024u;
struct Pixels {
 unsigned width{}, height{};
 // Top-left row order, straight sRGB color and alpha; low byte is red.
 std::vector<std::uint32_t> rgba;
};
constexpr std::uint32_t rgba(std::uint8_t r,std::uint8_t g,std::uint8_t b,std::uint8_t a=255) noexcept {
 return std::uint32_t(r)|(std::uint32_t(g)<<8)|(std::uint32_t(b)<<16)|(std::uint32_t(a)<<24);
}
void validate(const Pixels&);
// Load PNG or JPEG. The decoded dimensions must fit maxEdge.
[[nodiscard]] Pixels load(const std::filesystem::path&);
[[nodiscard]] std::vector<std::uint32_t> pack(std::span<const Pixels>);
}
