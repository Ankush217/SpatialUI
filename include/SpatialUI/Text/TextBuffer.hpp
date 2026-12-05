#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace spatialui::text {

struct TextRun {
    uint32_t startIndex{};
    uint32_t length{};
    uint32_t fontIndex{};
    float fontSize{};
    struct Color { float r{}, g{}, b{}, a{1.0f}; } color{};
};

class TextBuffer final {
public:
    TextBuffer() = default;

    void append(std::string_view text);
    void append(std::string_view text, uint32_t fontIndex, float fontSize,
                TextRun::Color color);
    void clear();

    [[nodiscard]] const std::vector<uint32_t>& codepoints() const { return codepoints_; }
    [[nodiscard]] const std::vector<TextRun>& runs() const { return runs_; }
    [[nodiscard]] const std::string& text() const { return text_; }

    [[nodiscard]] bool empty() const { return text_.empty(); }
    [[nodiscard]] std::size_t length() const { return text_.size(); }
    [[nodiscard]] std::size_t codepointCount() const { return codepoints_.size(); }

private:
    std::string text_;
    std::vector<uint32_t> codepoints_;
    std::vector<TextRun> runs_;
    uint32_t currentFontIndex_{};
    float currentFontSize_{16.0f};
    TextRun::Color currentColor_{1.0f, 1.0f, 1.0f, 1.0f};

    static std::vector<uint32_t> decodeUTF8(std::string_view text);
};

} // namespace spatialui::text
