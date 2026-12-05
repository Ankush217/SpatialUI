#pragma once
#include <cstdint>
#include <vector>
#include "SpatialUI/Text/TextVertexBuffer.hpp"

namespace spatialui::text {

struct AtlasGlyphInfo;
struct ShapedGlyphInfo;

struct TextDrawCommand {
    uint32_t startIndex{};
    uint32_t vertexCount{};
    uint64_t textureHandle{};
    float pushConstants[16]{};
};

class TextBatcher final {
public:
    TextBatcher() = default;

    void beginBatch();

    void addGlyphQuad(const AtlasGlyphInfo* glyph,
                      float x, float y, float scale,
                      float cr, float cg, float cb, float ca);

    void addTextQuads(const ShapedGlyphInfo* glyphs, uint32_t count,
                      const AtlasGlyphInfo* atlasInfos,
                      float startX, float startY, float scale,
                      float cr, float cg, float cb, float ca);

    void endBatch();

    [[nodiscard]] const std::vector<TextVertex>& vertices() const { return vertices_; }
    [[nodiscard]] const std::vector<TextDrawCommand>& commands() const { return commands_; }
    [[nodiscard]] bool empty() const { return vertices_.empty(); }
    void clear();

private:
    void emitGlyphQuad(const AtlasGlyphInfo* glyph,
                        float x0, float y0, float x1, float y1,
                        float cr, float cg, float cb, float ca);

    std::vector<TextVertex> vertices_;
    std::vector<TextDrawCommand> commands_;
    uint64_t currentTexture_{};
    uint32_t currentStart_{};
    bool batching_{};
};

} // namespace spatialui::text
