#pragma once
#include <cstdint>
#include <unordered_map>

namespace spatialui::text {

class CharacterMap final {
public:
    CharacterMap() = default;

    void addMapping(uint32_t codepoint, uint32_t glyphIndex) {
        map_[codepoint] = glyphIndex;
    }

    [[nodiscard]] uint32_t lookup(uint32_t codepoint) const {
        auto it = map_.find(codepoint);
        return (it != map_.end()) ? it->second : 0; // 0 = .notdef glyph
    }

    [[nodiscard]] bool hasCodepoint(uint32_t codepoint) const {
        return map_.count(codepoint) > 0;
    }

    [[nodiscard]] bool empty() const { return map_.empty(); }
    [[nodiscard]] std::size_t size() const { return map_.size(); }
    void clear() { map_.clear(); }

    [[nodiscard]] const std::unordered_map<uint32_t, uint32_t>& mappings() const { return map_; }

private:
    std::unordered_map<uint32_t, uint32_t> map_;
};

} // namespace spatialui::text
