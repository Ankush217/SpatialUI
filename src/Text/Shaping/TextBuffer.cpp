#include "SpatialUI/Text/TextBuffer.hpp"

namespace spatialui::text {

std::vector<uint32_t> TextBuffer::decodeUTF8(std::string_view text) {
    std::vector<uint32_t> result;
    result.reserve(text.size());

    for (std::size_t i = 0; i < text.size();) {
        uint32_t cp = 0;
        unsigned char c = static_cast<unsigned char>(text[i]);
        int len = 0;

        if (c < 0x80) { cp = c; len = 1; }
        else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; len = 2; }
        else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; len = 3; }
        else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; len = 4; }
        else { ++i; continue; }

        for (int j = 1; j < len && i + j < text.size(); ++j) {
            cp = (cp << 6) | (static_cast<unsigned char>(text[i + j]) & 0x3F);
        }
        i += len;
        result.push_back(cp);
    }

    return result;
}

void TextBuffer::append(std::string_view text) {
    if (text.empty()) return;

    auto newCodepoints = decodeUTF8(text);
    uint32_t start = static_cast<uint32_t>(codepoints_.size());

    text_.append(text);
    codepoints_.insert(codepoints_.end(), newCodepoints.begin(), newCodepoints.end());

    TextRun run;
    run.startIndex = start;
    run.length = static_cast<uint32_t>(newCodepoints.size());
    run.fontIndex = currentFontIndex_;
    run.fontSize = currentFontSize_;
    run.color = currentColor_;
    runs_.push_back(run);
}

void TextBuffer::append(std::string_view text, uint32_t fontIndex, float fontSize,
                        TextRun::Color color) {
    currentFontIndex_ = fontIndex;
    currentFontSize_ = fontSize;
    currentColor_ = color;
    append(text);
}

void TextBuffer::clear() {
    text_.clear();
    codepoints_.clear();
    runs_.clear();
}

} // namespace spatialui::text
