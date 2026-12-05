#include "SpatialUI/Text/FontDescriptor.hpp"

#include <stdexcept>

namespace spatialui::text {

void FontDescriptorSet::addDescriptor(FontDescriptor desc) {
    descriptors_.push_back(std::move(desc));
}

const FontDescriptor& FontDescriptorSet::descriptor(uint32_t index) const {
    if (index >= descriptors_.size()) {
        throw std::out_of_range("FontDescriptorSet::descriptor index out of range");
    }
    return descriptors_[index];
}

uint32_t FontDescriptorSet::count() const {
    return static_cast<uint32_t>(descriptors_.size());
}

void FontDescriptorSet::clear() {
    descriptors_.clear();
}

int FontDescriptorSet::findFamily(const std::string& family) const {
    for (std::size_t i = 0; i < descriptors_.size(); ++i) {
        if (descriptors_[i].familyName == family) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

} // namespace spatialui::text
