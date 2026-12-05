#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

namespace spatialui::text {

enum class BidiDirection : uint8_t {
    LTR,
    RTL,
    AUTO
};

enum class BidiLevel : uint8_t {
    LTR = 0,
    RTL = 1
};

struct BidiRun {
    uint32_t start{};
    uint32_t length{};
    BidiLevel level{};
};

class BidiAlgorithm final {
public:
    BidiAlgorithm() = default;

    [[nodiscard]] static std::vector<uint32_t> reorder(
        std::string_view text, BidiDirection baseDirection = BidiDirection::AUTO);

    [[nodiscard]] static std::vector<BidiLevel> getLevels(
        std::string_view text, BidiDirection baseDirection = BidiDirection::AUTO);

    [[nodiscard]] static std::vector<BidiRun> getRuns(
        std::string_view text, BidiDirection baseDirection = BidiDirection::AUTO);

    [[nodiscard]] static bool isRTL(uint32_t codepoint);

private:
    [[nodiscard]] static BidiLevel getCharDirection(uint32_t codepoint);
    [[nodiscard]] static std::vector<uint32_t> decodeUTF8(std::string_view text);
};

} // namespace spatialui::text
