#pragma once

#include <cstdint>
#include <string>

namespace spatialui::text {

class FontManager;
using FontHandle = std::uint32_t;

class InterFont final {
public:
    [[nodiscard]] static FontHandle loadDefault(FontManager& manager);
    [[nodiscard]] static FontHandle loadFromPath(FontManager& manager,
                                                  const std::string& path);
};

} // namespace spatialui::text
