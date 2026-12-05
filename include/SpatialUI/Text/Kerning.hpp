#pragma once

#include <cstdint>
#include <unordered_map>
#include <utility>

namespace spatialui::text {

class Kerning final {
public:
    Kerning() = default;

    void addPair(uint32_t left, uint32_t right, float value) {
        pairs_[key(left, right)] = value;
    }

    [[nodiscard]] float lookup(uint32_t left, uint32_t right) const {
        auto it = pairs_.find(key(left, right));
        return (it != pairs_.end()) ? it->second : 0.0f;
    }

    [[nodiscard]] bool empty() const { return pairs_.empty(); }
    [[nodiscard]] std::size_t size() const { return pairs_.size(); }
    void clear() { pairs_.clear(); }

private:
    [[nodiscard]] static uint64_t key(uint32_t left, uint32_t right) {
        return (static_cast<uint64_t>(left) << 32) | static_cast<uint64_t>(right);
    }

    std::unordered_map<uint64_t, float> pairs_;
};

} // namespace spatialui::text
