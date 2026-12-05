#pragma once
#include "SpatialUI/Tensor/Document.hpp"
#include <filesystem>
#include <memory>
#include <string_view>
#include <vector>
namespace spatialui::tensor {
void validUtf8(std::string_view);
std::vector<std::size_t> graphemes(std::string_view);
std::vector<std::size_t> documentGraphemes(std::string_view);
class TextEngine {
 struct Impl;std::unique_ptr<Impl> p_;
public:
 TextEngine(glass::Runtime&,const std::filesystem::path&);
 ~TextEngine();
 std::vector<uint32_t> shape(std::string_view,int caret=-1,int anchor=-1,int preeditEnd=-1,
                             std::span<const StyledRange> = {},bool document=false,bool hideCaret=false);
 std::vector<DocumentLine> wrap(std::string_view,std::span<const StyledRange>,float lineWidth);
 float caretX(std::string_view,std::span<const StyledRange>,std::size_t);
 std::optional<std::size_t> visualStep(std::string_view,std::span<const StyledRange>,std::size_t,int);
 std::size_t indexAtX(std::string_view,std::span<const StyledRange>,float);
};
}
