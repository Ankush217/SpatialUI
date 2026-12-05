#include "SpatialUI/Text/TextRenderer.hpp"
#include "SpatialUI/Text/FontManager.hpp"
#include "SpatialUI/Text/TextShaper.hpp"
#include "SpatialUI/Text/FontAtlas.hpp"
#include "SpatialUI/Text/TextBatcher.hpp"
#include "SpatialUI/Text/TextVertexBuffer.hpp"
#include "SpatialUI/Text/TextDrawPass.hpp"
#include "SpatialUI/Text/GlyphCache.hpp"
#include "SpatialUI/Text/Font.hpp"
#include "SpatialUI/Text/GlyphMetrics.hpp"
#include "SpatialUI/Text/GlyphOutline.hpp"

namespace spatialui::text {

struct TextRenderer::Impl {
    FontManager fontManager;
    TextBatcher batcher;
    TextVertexBuffer vertexBuffer;
    TextDrawPass drawPass;
    GlyphCache glyphCache;
    bool initialized{};

    bool initializeRenderer(void* device, void* physicalDevice, void* renderPass, void* allocator) {
        if (!fontManager.initialize()) return false;
        if (!drawPass.initialize(device, renderPass, physicalDevice, allocator)) return false;
        if (!vertexBuffer.initialize(device, physicalDevice, allocator)) return false;
        initialized = true;
        return true;
    }

    void shutdownRenderer() {
        vertexBuffer.shutdown();
        drawPass.shutdown();
        fontManager.shutdown();
        initialized = false;
    }

    const AtlasGlyphInfo* ensureGlyph(uint32_t glyphIndex, FontHandle fontHandle, float fontSize) {
        auto* cached = glyphCache.find(glyphIndex, fontHandle);
        if (cached && cached->isValid()) return cached->atlasInfo;

        auto* font = fontManager.getFont(fontHandle);
        if (!font) return nullptr;

        float scale = fontSize / font->metrics().emSize;

        const auto& outline = font->outline(glyphIndex);
        const auto& gm = font->glyphMetrics(glyphIndex);

        if (outline.empty()) {
            CachedGlyph cg;
            cg.glyphIndex = glyphIndex;
            cg.atlasInfo = nullptr;
            cg.advance = gm.advanceWidth;
            glyphCache.insert(glyphIndex, fontHandle, cg);
            return nullptr;
        }

        auto pixW = static_cast<uint32_t>(gm.width * scale * 64.0f + 4);
        auto pixH = static_cast<uint32_t>(gm.height * scale * 64.0f + 4);
        if (pixW < 4) pixW = 4;
        if (pixH < 4) pixH = 4;

        std::vector<uint8_t> sdf(pixW * pixH * 3, 128);

        auto* info = fontManager.atlas()->addGlyph(
            glyphIndex, sdf.data(), pixW, pixH,
            gm.bearingX * scale, gm.bearingY * scale,
            gm.advanceWidth * scale);

        CachedGlyph cg;
        cg.glyphIndex = glyphIndex;
        cg.atlasInfo = info;
        cg.advance = gm.advanceWidth * scale;
        cg.bearingX = gm.bearingX * scale;
        cg.bearingY = gm.bearingY * scale;
        cg.width = gm.width * scale;
        cg.height = gm.height * scale;
        glyphCache.insert(glyphIndex, fontHandle, cg);

        return info;
    }

    void renderSingleText(void* commandBuffer,
                          std::string_view text,
                          float x, float y, float fontSize,
                          float r, float g, float b, float a,
                          FontHandle font,
                          uint32_t fbW, uint32_t fbH,
                          const float* vp) {
        auto* shaper = fontManager.shaper();
        if (!shaper) return;

        auto shaped = shaper->shape(text, fontSize);
        if (shaped.empty()) return;

        batcher.beginBatch();
        float penX = x;
        float penY = y;

        for (auto& sg : shaped.glyphs) {
            if (sg.advanceX == 0.0f && sg.advanceY == 0.0f) continue;

            auto* atlasInfo = ensureGlyph(sg.glyphIndex, font, fontSize);
            if (!atlasInfo) {
                penX += sg.advanceX;
                continue;
            }

            batcher.addGlyphQuad(atlasInfo, penX, penY, 1.0f, r, g, b, a);
            penX += sg.advanceX;
        }
        batcher.endBatch();

        if (!batcher.vertices().empty()) {
            vertexBuffer.upload(batcher.vertices().data(),
                                static_cast<uint32_t>(batcher.vertices().size()));
            vertexBuffer.bind(commandBuffer);
            drawPass.begin(commandBuffer, fbW, fbH);
            drawPass.drawText(commandBuffer,
                              nullptr,
                              vertexBuffer.vertexCount(),
                              nullptr,
                              nullptr,
                              vp);
            drawPass.end(commandBuffer);
        }
        batcher.clear();
    }
};

TextRenderer::TextRenderer() : impl_(std::make_unique<Impl>()) {}
TextRenderer::~TextRenderer() { shutdown(); }

bool TextRenderer::initialize(void* device, void* physicalDevice, void* renderPass, void* allocator) {
    return impl_->initializeRenderer(device, physicalDevice, renderPass, allocator);
}

void TextRenderer::shutdown() {
    if (impl_) impl_->shutdownRenderer();
}

void TextRenderer::drawText(void* commandBuffer,
                               std::string_view text,
                               float x, float y, float fontSize,
                               float r, float g, float b, float a,
                               FontHandle font,
                               uint32_t framebufferWidth, uint32_t framebufferHeight,
                               const float* viewProjectionMatrix) {
    impl_->renderSingleText(commandBuffer, text, x, y, fontSize,
                            r, g, b, a, font,
                            framebufferWidth, framebufferHeight,
                            viewProjectionMatrix);
}

FontManager* TextRenderer::fontManager() {
    return &impl_->fontManager;
}

} // namespace spatialui::text
