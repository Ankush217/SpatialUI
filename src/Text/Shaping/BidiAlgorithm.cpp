#include "SpatialUI/Text/BidiAlgorithm.hpp"
#include <algorithm>
#include <numeric>

namespace spatialui::text {

bool BidiAlgorithm::isRTL(uint32_t codepoint) {
    if (codepoint >= 0x0590 && codepoint <= 0x05FF) return true;
    if (codepoint >= 0x0600 && codepoint <= 0x06FF) return true;
    if (codepoint >= 0x0750 && codepoint <= 0x077F) return true;
    if (codepoint >= 0x08A0 && codepoint <= 0x08FF) return true;
    if (codepoint >= 0xFB50 && codepoint <= 0xFDFF) return true;
    if (codepoint >= 0xFE70 && codepoint <= 0xFEFF) return true;
    if (codepoint >= 0x0700 && codepoint <= 0x074F) return true;
    if (codepoint >= 0x0780 && codepoint <= 0x07BF) return true;
    return false;
}

BidiLevel BidiAlgorithm::getCharDirection(uint32_t codepoint) {
    return isRTL(codepoint) ? BidiLevel::RTL : BidiLevel::LTR;
}

std::vector<uint32_t> BidiAlgorithm::decodeUTF8(std::string_view text) {
    std::vector<uint32_t> codepoints;
    codepoints.reserve(text.size());

    std::size_t i = 0;
    while (i < text.size()) {
        uint32_t cp = 0;
        unsigned char c = static_cast<unsigned char>(text[i]);

        if (c < 0x80) {
            cp = c;
            i += 1;
        } else if ((c & 0xE0) == 0xC0) {
            cp = (c & 0x1F) << 6;
            if (i + 1 < text.size()) {
                cp |= (static_cast<unsigned char>(text[i + 1]) & 0x3F);
            }
            i += 2;
        } else if ((c & 0xF0) == 0xE0) {
            cp = (c & 0x0F) << 12;
            if (i + 1 < text.size()) {
                cp |= (static_cast<unsigned char>(text[i + 1]) & 0x3F) << 6;
            }
            if (i + 2 < text.size()) {
                cp |= (static_cast<unsigned char>(text[i + 2]) & 0x3F);
            }
            i += 3;
        } else if ((c & 0xF8) == 0xF0) {
            cp = (c & 0x07) << 18;
            if (i + 1 < text.size()) {
                cp |= (static_cast<unsigned char>(text[i + 1]) & 0x3F) << 12;
            }
            if (i + 2 < text.size()) {
                cp |= (static_cast<unsigned char>(text[i + 2]) & 0x3F) << 6;
            }
            if (i + 3 < text.size()) {
                cp |= (static_cast<unsigned char>(text[i + 3]) & 0x3F);
            }
            i += 4;
        } else {
            cp = 0xFFFD;
            i += 1;
        }

        codepoints.push_back(cp);
    }

    return codepoints;
}

std::vector<BidiLevel> BidiAlgorithm::getLevels(
    std::string_view text, BidiDirection baseDirection) {

    auto codepoints = decodeUTF8(text);
    std::vector<BidiLevel> levels(codepoints.size());

    BidiLevel baseLevel = BidiLevel::LTR;
    if (baseDirection == BidiDirection::RTL) {
        baseLevel = BidiLevel::RTL;
    } else if (baseDirection == BidiDirection::AUTO) {
        for (uint32_t cp : codepoints) {
            if (isRTL(cp)) {
                baseLevel = BidiLevel::RTL;
                break;
            }
            if (cp >= 0x0041 && cp <= 0x005A) break;
            if (cp >= 0x0061 && cp <= 0x007A) break;
        }
    }

    for (std::size_t i = 0; i < codepoints.size(); ++i) {
        levels[i] = getCharDirection(codepoints[i]);
        if (levels[i] == baseLevel && baseLevel == BidiLevel::RTL) {
            levels[i] = static_cast<BidiLevel>(static_cast<uint8_t>(baseLevel) + 2);
        }
    }

    return levels;
}

std::vector<uint32_t> BidiAlgorithm::reorder(
    std::string_view text, BidiDirection baseDirection) {

    auto codepoints = decodeUTF8(text);
    std::vector<uint32_t> order(codepoints.size());
    std::iota(order.begin(), order.end(), 0u);

    auto levels = getLevels(text, baseDirection);

    uint32_t maxLevel = 0;
    for (auto lvl : levels) {
        if (static_cast<uint8_t>(lvl) > maxLevel) {
            maxLevel = static_cast<uint8_t>(lvl);
        }
    }

    for (uint32_t level = maxLevel; level > 0; --level) {
        uint32_t start = 0;
        while (start < levels.size()) {
            if (static_cast<uint8_t>(levels[start]) >= level) {
                uint32_t end = start;
                while (end < levels.size() && static_cast<uint8_t>(levels[end]) >= level) {
                    ++end;
                }
                std::reverse(order.begin() + start, order.begin() + end);
                start = end;
            } else {
                ++start;
            }
        }
    }

    return order;
}

std::vector<BidiRun> BidiAlgorithm::getRuns(
    std::string_view text, BidiDirection baseDirection) {

    std::vector<BidiRun> runs;
    auto codepoints = decodeUTF8(text);
    if (codepoints.empty()) return runs;

    auto levels = getLevels(text, baseDirection);

    uint32_t start = 0;
    BidiLevel currentLevel = levels[0];

    for (std::size_t i = 1; i <= levels.size(); ++i) {
        if (i == levels.size() || levels[i] != currentLevel) {
            BidiRun run;
            run.start = start;
            run.length = static_cast<uint32_t>(i - start);
            run.level = currentLevel;
            runs.push_back(run);
            if (i < levels.size()) {
                start = static_cast<uint32_t>(i);
                currentLevel = levels[i];
            }
        }
    }

    return runs;
}

} // namespace spatialui::text
