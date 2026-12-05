#include "SpatialUI/Text/TextRenderer.hpp"
#include "SpatialUI/Text/FontManager.hpp"
#include "SpatialUI/Text/TextBatcher.hpp"
#include "SpatialUI/Text/TextPipeline.hpp"
#include "SpatialUI/Text/TextVertexBuffer.hpp"
#include "SpatialUI/Text/FontAtlas.hpp"

#include <ft2build.h>
#include FT_FREETYPE_H

#include <hb.h>
#include <hb-ft.h>

#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>

#include <algorithm>
#include <cstring>
#include <unordered_map>
#include <vector>

namespace spatialui::text {

struct TextRenderer::Impl {
    VkDevice device{VK_NULL_HANDLE};
    FT_Library ftLibrary{};
    hb_buffer_t* hbBuffer{};

    FontManager fontManager;
    TextBatcher batcher;
    TextPipeline pipeline;
    TextVertexBuffer vertexBuffer;

    struct FontEntry {
        FontHandle handle{};
        std::string path;
        FT_Face ftFace{};
        hb_font_t* hbFont{};
        std::unordered_map<uint32_t, const AtlasGlyphInfo*> glyphCache;
    };

    std::vector<FontEntry> fonts;
    std::unordered_map<FontHandle, std::size_t> fontMap;
    bool initialized{};

    bool initialize(void* device_, void* physicalDevice, void* renderPass, void* allocator) {
        if (initialized) return true;

        device = static_cast<VkDevice>(device_);

        if (FT_Init_FreeType(&ftLibrary) != 0) {
            return false;
        }

        hbBuffer = hb_buffer_create();
        if (!hbBuffer) {
            FT_Done_FreeType(ftLibrary);
            ftLibrary = nullptr;
            return false;
        }

        if (!fontManager.initialize()) {
            destroyCore();
            return false;
        }

        if (!pipeline.initialize(device_, renderPass)) {
            destroyCore();
            return false;
        }

        if (!vertexBuffer.initialize(device_, physicalDevice, allocator)) {
            pipeline.shutdown();
            destroyCore();
            return false;
        }

        initialized = true;
        return true;
    }

    void destroyCore() {
        if (hbBuffer) {
            hb_buffer_destroy(hbBuffer);
            hbBuffer = nullptr;
        }
        if (ftLibrary) {
            FT_Done_FreeType(ftLibrary);
            ftLibrary = nullptr;
        }
        fontManager.shutdown();
    }

    void shutdown() {
        if (!initialized) return;

        vkDeviceWaitIdle(device);

        vertexBuffer.shutdown();
        pipeline.shutdown();

        for (auto& entry : fonts) {
            if (entry.hbFont) {
                hb_font_destroy(entry.hbFont);
                entry.hbFont = nullptr;
            }
            if (entry.ftFace) {
                FT_Done_Face(entry.ftFace);
                entry.ftFace = nullptr;
            }
        }
        fonts.clear();
        fontMap.clear();

        destroyCore();

        device = VK_NULL_HANDLE;
        initialized = false;
    }

    FontHandle loadFont(std::string_view path) {
        if (!initialized) return 0;

        FontHandle handle = fontManager.loadFont(std::string(path));
        if (handle == 0) return 0;

        FT_Face ftFace{};
        if (FT_New_Face(ftLibrary, std::string(path).c_str(), 0, &ftFace) != 0) {
            return handle;
        }

        hb_font_t* hbFont = hb_ft_font_create(ftFace, nullptr);
        if (!hbFont) {
            FT_Done_Face(ftFace);
            return handle;
        }

        FontEntry entry;
        entry.handle = handle;
        entry.path = path;
        entry.ftFace = ftFace;
        entry.hbFont = hbFont;

        const std::size_t idx = fonts.size();
        fonts.push_back(std::move(entry));
        fontMap[handle] = idx;

        return handle;
    }

    FontEntry* findFont(FontHandle handle) {
        const auto it = fontMap.find(handle);
        if (it == fontMap.end()) return nullptr;
        return &fonts[it->second];
    }

    void rasterizeGlyph(FontEntry& entry, uint32_t glyphIndex, float fontSize) {
        if (entry.glyphCache.count(glyphIndex) != 0) return;
        if (!entry.ftFace) {
            entry.glyphCache[glyphIndex] = nullptr;
            return;
        }

        FT_Set_Pixel_Sizes(entry.ftFace, 0, static_cast<FT_UInt>(fontSize));

        if (FT_Load_Glyph(entry.ftFace, glyphIndex, FT_LOAD_DEFAULT) != 0) {
            entry.glyphCache[glyphIndex] = nullptr;
            return;
        }

        if (FT_Render_Glyph(entry.ftFace->glyph, FT_RENDER_MODE_NORMAL) != 0) {
            entry.glyphCache[glyphIndex] = nullptr;
            return;
        }

        const FT_GlyphSlot slot = entry.ftFace->glyph;

        const uint32_t w = slot->bitmap.width;
        const uint32_t h = slot->bitmap.rows;

        if (w == 0 || h == 0) {
            entry.glyphCache[glyphIndex] = nullptr;
            return;
        }

        const float offX = static_cast<float>(slot->bitmap_left);
        const float offY = static_cast<float>(slot->bitmap_top);
        const float adv = static_cast<float>(slot->advance.x) / 64.0f;

        std::vector<uint8_t> pixels(static_cast<std::size_t>(w) * h * 3);
        for (uint32_t row = 0; row < h; ++row) {
            const uint8_t* src = slot->bitmap.buffer + row * slot->bitmap.pitch;
            for (uint32_t col = 0; col < w; ++col) {
                const uint8_t val = src[col];
                const std::size_t idx = (static_cast<std::size_t>(row) * w + col) * 3;
                pixels[idx + 0] = val;
                pixels[idx + 1] = val;
                pixels[idx + 2] = val;
            }
        }

        const AtlasGlyphInfo* info = fontManager.atlas()->addGlyph(
            glyphIndex, pixels.data(), w, h, offX, offY, adv);

        entry.glyphCache[glyphIndex] = info;
    }

    void drawText(void* commandBuffer,
                  std::string_view text,
                  float x, float y, float fontSize,
                  float r, float g, float b, float a,
                  FontHandle font,
                  uint32_t fbWidth, uint32_t fbHeight,
                  const float* vpMatrix) {
        if (!initialized || !commandBuffer || text.empty()) return;

        FontEntry* entry = findFont(font);
        if (!entry || !entry->hbFont) return;

        hb_buffer_t* buf = hbBuffer;
        hb_buffer_clear_contents(buf);
        hb_buffer_add_utf8(buf, text.data(),
                           static_cast<int>(text.size()), 0,
                           static_cast<int>(text.size()));
        hb_buffer_set_direction(buf, HB_DIRECTION_LTR);
        hb_buffer_set_script(buf, HB_SCRIPT_LATIN);
        hb_buffer_set_language(buf, hb_language_from_string("en", -1));

        hb_font_set_scale(entry->hbFont,
                          static_cast<int>(fontSize * 64.0f),
                          static_cast<int>(fontSize * 64.0f));
        hb_font_set_ppem(entry->hbFont,
                         static_cast<unsigned int>(fontSize),
                         static_cast<unsigned int>(fontSize));

        hb_shape(entry->hbFont, buf, nullptr, 0);

        unsigned int glyphCount = 0;
        hb_glyph_info_t* infos = hb_buffer_get_glyph_infos(buf, &glyphCount);
        hb_glyph_position_t* positions =
            hb_buffer_get_glyph_positions(buf, &glyphCount);

        if (!infos || !positions || glyphCount == 0) return;

        constexpr float kFixedToFloat = 1.0f / 64.0f;

        for (unsigned int i = 0; i < glyphCount; ++i) {
            rasterizeGlyph(*entry, infos[i].codepoint, fontSize);
        }

        batcher.beginBatch();
        float penX = x;

        for (unsigned int i = 0; i < glyphCount; ++i) {
            const uint32_t glyphIdx = infos[i].codepoint;

            const auto cacheIt = entry->glyphCache.find(glyphIdx);
            if (cacheIt != entry->glyphCache.end() && cacheIt->second != nullptr) {
                const AtlasGlyphInfo* info = cacheIt->second;
                const float offsetX =
                    static_cast<float>(positions[i].x_offset) * kFixedToFloat;
                const float offsetY =
                    static_cast<float>(positions[i].y_offset) * kFixedToFloat;

                batcher.addGlyphQuad(info,
                                     penX + offsetX, y + offsetY, 1.0f,
                                     r, g, b, a);
            }

            penX += static_cast<float>(positions[i].x_advance) * kFixedToFloat;
        }

        batcher.endBatch();

        if (!batcher.empty()) {
            vertexBuffer.upload(batcher.vertices().data(),
                                static_cast<uint32_t>(batcher.vertices().size()));
        }

        VkCommandBuffer cmd = static_cast<VkCommandBuffer>(commandBuffer);

        VkViewport viewport{};
        viewport.x = 0.0f;
        viewport.y = 0.0f;
        viewport.width = static_cast<float>(fbWidth);
        viewport.height = static_cast<float>(fbHeight);
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;
        vkCmdSetViewport(cmd, 0, 1, &viewport);

        VkRect2D scissor{};
        scissor.offset = {0, 0};
        scissor.extent = {fbWidth, fbHeight};
        vkCmdSetScissor(cmd, 0, 1, &scissor);

        if (vpMatrix) {
            pipeline.pushConstants(cmd, vpMatrix, 64);
        }

        pipeline.bind(cmd);
        vertexBuffer.bind(cmd);

        if (vertexBuffer.vertexCount() > 0) {
            vkCmdDraw(cmd, vertexBuffer.vertexCount(), 1, 0, 0);
        }

        batcher.clear();
    }
};

TextRenderer::TextRenderer()
    : impl_(std::make_unique<Impl>()) {}

TextRenderer::~TextRenderer() {
    shutdown();
}

bool TextRenderer::initialize(void* device, void* physicalDevice,
                              void* renderPass, void* allocator) {
    return impl_->initialize(device, physicalDevice, renderPass, allocator);
}

void TextRenderer::shutdown() {
    impl_->shutdown();
}

FontHandle TextRenderer::loadFont(std::string_view path) {
    return impl_->loadFont(path);
}

void TextRenderer::drawText(void* commandBuffer,
                            std::string_view text,
                            float x, float y, float fontSize,
                            float r, float g, float b, float a,
                            FontHandle font,
                            uint32_t framebufferWidth, uint32_t framebufferHeight,
                            const float* viewProjectionMatrix) {
    impl_->drawText(commandBuffer, text, x, y, fontSize,
                    r, g, b, a, font,
                    framebufferWidth, framebufferHeight,
                    viewProjectionMatrix);
}

FontManager* TextRenderer::fontManager() {
    return &impl_->fontManager;
}

} // namespace spatialui::text
