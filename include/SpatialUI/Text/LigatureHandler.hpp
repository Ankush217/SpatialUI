#pragma once

#include <cstdint>
#include <string_view>
#include <vector>
#include <unordered_map>

namespace spatialui::text {

struct LigatureRule {
    std::vector<uint32_t> input;       // Input codepoints
    uint32_t output{};                 // Replacement glyph index
    uint32_t componentCount{};         // Number of components (for partial matching)
};

class LigatureHandler final {
public:
    LigatureHandler() = default;

    void addRule(LigatureRule rule);

    [[nodiscard]] std::vector<std::pair<std::size_t, const LigatureRule*>>
        findLigatures(const std::vector<uint32_t>& codepoints) const;

    [[nodiscard]] std::vector<uint32_t> apply(
        const std::vector<uint32_t>& codepoints) const;

    [[nodiscard]] bool empty() const { return rules_.empty(); }
    void clear() { rules_.clear(); rulesByFirst_.clear(); }

private:
    std::vector<LigatureRule> rules_;
    std::unordered_map<uint32_t, std::vector<std::size_t>> rulesByFirst_;
};

} // namespace spatialui::text
