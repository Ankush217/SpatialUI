#include "SpatialUI/Text/ScriptDetector.hpp"

namespace spatialui::text {

Script ScriptDetector::detect(uint32_t cp) {
    // Latin
    if ((cp >= 0x0020 && cp <= 0x007F) ||  // Basic Latin
        (cp >= 0x00A0 && cp <= 0x00FF) ||  // Latin-1 Supplement
        (cp >= 0x0100 && cp <= 0x017F) ||  // Latin Extended-A
        (cp >= 0x0180 && cp <= 0x024F) ||  // Latin Extended-B
        (cp >= 0x0250 && cp <= 0x02AF) ||  // IPA Extensions
        (cp >= 0x1E00 && cp <= 0x1EFF))    // Latin Extended Additional
        return Script::Latin;

    // Cyrillic
    if ((cp >= 0x0400 && cp <= 0x04FF) ||  // Cyrillic
        (cp >= 0x0500 && cp <= 0x052F) ||  // Cyrillic Supplement
        (cp >= 0x2DE0 && cp <= 0x2DFF) ||  // Cyrillic Extended-A
        (cp >= 0xA640 && cp <= 0xA69F))    // Cyrillic Extended-B
        return Script::Cyrillic;

    // Greek
    if ((cp >= 0x0370 && cp <= 0x03FF) ||  // Greek and Coptic
        (cp >= 0x1F00 && cp <= 0x1FFF))    // Greek Extended
        return Script::Greek;

    // Arabic
    if ((cp >= 0x0600 && cp <= 0x06FF) ||
        (cp >= 0x0750 && cp <= 0x077F) ||
        (cp >= 0x08A0 && cp <= 0x08FF) ||
        (cp >= 0xFB50 && cp <= 0xFDFF) ||
        (cp >= 0xFE70 && cp <= 0xFEFF))
        return Script::Arabic;

    // Hebrew
    if (cp >= 0x0590 && cp <= 0x05FF)
        return Script::Hebrew;

    // Devanagari
    if ((cp >= 0x0900 && cp <= 0x097F) ||
        (cp >= 0xA8E0 && cp <= 0xA8FF))
        return Script::Devanagari;

    // Thai
    if (cp >= 0x0E00 && cp <= 0x0E7F)
        return Script::Thai;

    // CJK
    if ((cp >= 0x4E00 && cp <= 0x9FFF) ||  // CJK Unified Ideographs
        (cp >= 0x3400 && cp <= 0x4DBF) ||  // CJK Extension A
        (cp >= 0x20000 && cp <= 0x2A6DF) || // CJK Extension B
        (cp >= 0x3000 && cp <= 0x303F) ||  // CJK Symbols
        (cp >= 0x3040 && cp <= 0x309F) ||  // Hiragana
        (cp >= 0x30A0 && cp <= 0x30FF) ||  // Katakana
        (cp >= 0xFF00 && cp <= 0xFFEF))    // Fullwidth Forms
        return Script::CJK;

    // Hangul
    if ((cp >= 0xAC00 && cp <= 0xD7AF) ||
        (cp >= 0x1100 && cp <= 0x11FF) ||
        (cp >= 0x3130 && cp <= 0x318F))
        return Script::Hangul;

    return Script::Unknown;
}

Script ScriptDetector::detectString(std::string_view text) {
    Script dominant = Script::Unknown;
    int counts[static_cast<int>(Script::Unknown)] = {};

    // Simple: detect by UTF-8 codepoints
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

        Script s = detect(cp);
        if (s != Script::Unknown) {
            counts[static_cast<int>(s)]++;
        }
    }

    int maxCount = 0;
    for (int i = 0; i < static_cast<int>(Script::Unknown); ++i) {
        if (counts[i] > maxCount) {
            maxCount = counts[i];
            dominant = static_cast<Script>(i);
        }
    }

    return dominant;
}

const char* ScriptDetector::scriptName(Script script) {
    switch (script) {
        case Script::Latin: return "Latin";
        case Script::Cyrillic: return "Cyrillic";
        case Script::Greek: return "Greek";
        case Script::Arabic: return "Arabic";
        case Script::Hebrew: return "Hebrew";
        case Script::Devanagari: return "Devanagari";
        case Script::CJK: return "CJK";
        case Script::Thai: return "Thai";
        case Script::Hangul: return "Hangul";
        case Script::Unknown: return "Unknown";
    }
    return "Unknown";
}

} // namespace spatialui::text
