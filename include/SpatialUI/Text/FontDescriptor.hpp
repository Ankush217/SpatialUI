#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace spatialui::text {

enum class FontWeight : uint16_t {
    Thin = 100,
    ExtraLight = 200,
    Light = 300,
    Regular = 400,
    Medium = 500,
    SemiBold = 600,
    Bold = 700,
    ExtraBold = 800,
    Black = 900
};

enum class FontStyle : uint8_t {
    Normal,
    Italic,
    Oblique
};

struct FontDescriptor {
    std::string filePath;
    std::string familyName;
    std::string styleName;
    FontWeight weight{FontWeight::Regular};
    FontStyle style{FontStyle::Normal};
    uint32_t index{};

    [[nodiscard]] bool isValid() const { return !filePath.empty(); }
};

struct FontVariation {
    uint32_t tag{};
    float value{};
};

class FontDescriptorSet final {
public:
    FontDescriptorSet() = default;

    void addDescriptor(FontDescriptor desc);
    [[nodiscard]] const FontDescriptor& descriptor(uint32_t index) const;
    [[nodiscard]] uint32_t count() const;
    void clear();

    [[nodiscard]] int findFamily(const std::string& family) const;

private:
    std::vector<FontDescriptor> descriptors_;
};

} // namespace spatialui::text
