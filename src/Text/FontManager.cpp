#include "SpatialUI/Text/FontManager.hpp"
#include "SpatialUI/Text/Font.hpp"
#include "SpatialUI/Text/FontAtlas.hpp"
#include "SpatialUI/Text/TextShaper.hpp"

#include <algorithm>
#include <cassert>

namespace spatialui::text {

struct FontManager::Impl {
    std::vector<std::unique_ptr<Font>> fonts;
    std::vector<FontHandle> handles;
    std::unordered_map<FontHandle, std::size_t> handleToIndex;
    std::unique_ptr<FontAtlas> fontAtlas;
    std::unique_ptr<TextShaper> textShaper;
    FontHandle nextHandle{1};
    bool initialized{false};

    FontHandle allocateHandle() {
        return nextHandle++;
    }
};

FontManager::FontManager()
    : impl_(std::make_unique<Impl>()) {
}

FontManager::~FontManager() {
    shutdown();
}

bool FontManager::initialize() {
    if (impl_->initialized) {
        return true;
    }

    try {
        impl_->fontAtlas = std::make_unique<FontAtlas>();
        impl_->textShaper = std::make_unique<TextShaper>();
    } catch (...) {
        return false;
    }

    impl_->initialized = true;
    return true;
}

void FontManager::shutdown() {
    if (!impl_->initialized) {
        return;
    }

    impl_->textShaper.reset();
    impl_->fontAtlas.reset();
    impl_->fonts.clear();
    impl_->handles.clear();
    impl_->handleToIndex.clear();
    impl_->nextHandle = 1;
    impl_->initialized = false;
}

FontHandle FontManager::loadFont(const std::string& path) {
    if (!impl_->initialized) {
        return INVALID_FONT;
    }

    try {
        Font font = Font::loadFromFile(path);
        FontHandle handle = impl_->allocateHandle();
        std::size_t index = impl_->fonts.size();

        impl_->fonts.push_back(std::make_unique<Font>(std::move(font)));
        impl_->handles.push_back(handle);
        impl_->handleToIndex[handle] = index;

        return handle;
    } catch (...) {
        return INVALID_FONT;
    }
}

FontHandle FontManager::loadFontFromMemory(const std::uint8_t* data, std::size_t size) {
    if (!impl_->initialized || !data || size == 0) {
        return INVALID_FONT;
    }

    try {
        Font font = Font::loadFromMemory(data, size);
        FontHandle handle = impl_->allocateHandle();
        std::size_t index = impl_->fonts.size();

        impl_->fonts.push_back(std::make_unique<Font>(std::move(font)));
        impl_->handles.push_back(handle);
        impl_->handleToIndex[handle] = index;

        return handle;
    } catch (...) {
        return INVALID_FONT;
    }
}

const Font* FontManager::getFont(FontHandle handle) const {
    if (!impl_->initialized || handle == INVALID_FONT) {
        return nullptr;
    }

    auto it = impl_->handleToIndex.find(handle);
    if (it == impl_->handleToIndex.end()) {
        return nullptr;
    }

    return impl_->fonts[it->second].get();
}

FontAtlas* FontManager::atlas() {
    return impl_->fontAtlas.get();
}

const FontAtlas* FontManager::atlas() const {
    return impl_->fontAtlas.get();
}

TextShaper* FontManager::shaper() {
    return impl_->textShaper.get();
}

const TextShaper* FontManager::shaper() const {
    return impl_->textShaper.get();
}

FontHandle FontManager::defaultFont() const {
    if (impl_->handles.empty()) {
        return INVALID_FONT;
    }
    return impl_->handles.front();
}

std::size_t FontManager::fontCount() const {
    return impl_->fonts.size();
}

void FontManager::unloadFont(FontHandle handle) {
    if (!impl_->initialized || handle == INVALID_FONT) {
        return;
    }

    auto it = impl_->handleToIndex.find(handle);
    if (it == impl_->handleToIndex.end()) {
        return;
    }

    std::size_t index = it->second;

    impl_->fonts[index].reset();
    impl_->fonts.erase(impl_->fonts.begin() + static_cast<std::ptrdiff_t>(index));
    impl_->handles.erase(impl_->handles.begin() + static_cast<std::ptrdiff_t>(index));
    impl_->handleToIndex.erase(it);

    for (std::size_t i = index; i < impl_->handles.size(); ++i) {
        impl_->handleToIndex[impl_->handles[i]] = i;
    }
}

} // namespace spatialui::text
