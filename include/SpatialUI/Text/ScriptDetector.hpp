#pragma once
#include <cstdint>
#include <string_view>

namespace spatialui::text {

enum class Script : uint8_t {
    Latin,
    Cyrillic,
    Greek,
    Arabic,
    Hebrew,
    Devanagari,
    CJK,         // Chinese/Japanese/Korean
    Thai,
    Hangul,
    Unknown
};

class ScriptDetector final {
public:
    ScriptDetector() = default;

    [[nodiscard]] static Script detect(uint32_t codepoint);
    [[nodiscard]] static Script detectString(std::string_view text);
    [[nodiscard]] static const char* scriptName(Script script);
};

} // namespace spatialui::text
