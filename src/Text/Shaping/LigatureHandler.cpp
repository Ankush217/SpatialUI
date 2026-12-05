#include "SpatialUI/Text/LigatureHandler.hpp"
#include <algorithm>

namespace spatialui::text {

void LigatureHandler::addRule(LigatureRule rule) {
    if (rule.input.empty()) return;
    std::size_t index = rules_.size();
    rulesByFirst_[rule.input[0]].push_back(index);
    rules_.push_back(std::move(rule));
}

std::vector<std::pair<std::size_t, const LigatureRule*>>
LigatureHandler::findLigatures(const std::vector<uint32_t>& codepoints) const {

    std::vector<std::pair<std::size_t, const LigatureRule*>> result;

    for (std::size_t i = 0; i < codepoints.size(); ++i) {
        auto it = rulesByFirst_.find(codepoints[i]);
        if (it == rulesByFirst_.end()) continue;

        for (std::size_t ruleIdx : it->second) {
            const auto& rule = rules_[ruleIdx];
            if (rule.input.size() > codepoints.size() - i) continue;

            bool match = true;
            for (std::size_t j = 1; j < rule.input.size(); ++j) {
                if (codepoints[i + j] != rule.input[j]) {
                    match = false;
                    break;
                }
            }

            if (match) {
                result.push_back({i, &rule});
                i += rule.input.size() - 1;
                break;
            }
        }
    }

    return result;
}

std::vector<uint32_t> LigatureHandler::apply(
    const std::vector<uint32_t>& codepoints) const {

    std::vector<uint32_t> result;
    std::size_t i = 0;

    while (i < codepoints.size()) {
        auto it = rulesByFirst_.find(codepoints[i]);
        bool found = false;

        if (it != rulesByFirst_.end()) {
            auto sortedIndices = it->second;
            std::sort(sortedIndices.begin(), sortedIndices.end(),
                [this](std::size_t a, std::size_t b) {
                    return rules_[a].input.size() > rules_[b].input.size();
                });

            for (std::size_t ruleIdx : sortedIndices) {
                const auto& rule = rules_[ruleIdx];
                if (rule.input.size() > codepoints.size() - i) continue;

                bool match = true;
                for (std::size_t j = 0; j < rule.input.size(); ++j) {
                    if (codepoints[i + j] != rule.input[j]) {
                        match = false;
                        break;
                    }
                }

                if (match) {
                    result.push_back(rule.output);
                    i += rule.input.size();
                    found = true;
                    break;
                }
            }
        }

        if (!found) {
            result.push_back(codepoints[i]);
            ++i;
        }
    }

    return result;
}

} // namespace spatialui::text
