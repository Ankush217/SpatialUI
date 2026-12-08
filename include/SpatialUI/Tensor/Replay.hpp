#pragma once
#include "Scene.hpp"
#include <filesystem>
#include <variant>
namespace spatialui::tensor {
struct CaptionChange {Text resource;std::string value;};
struct CaptionCreate {Text resource;std::string value;};
struct CaptionRelease {Text resource;};
struct SelectChange {Id element;};
struct ReplayTick {glass::Input input;int width=0,height=0;};
struct ReplayViews {Views views;};
struct RuntimeChange {std::size_t offset;std::vector<uint32_t> words;};
using ReplayEvent=std::variant<ReplayTick,std::vector<Edit>,CaptionChange,SelectChange,ReplayViews,RuntimeChange,SceneChanges,CaptionCreate,CaptionRelease>;
class Tape {
 std::vector<ReplayEvent> data_;
public:
 [[nodiscard]] const std::vector<ReplayEvent>& events()const{return data_;}
 void append(ReplayEvent);
 void save(const std::filesystem::path&)const;
 static Tape load(const std::filesystem::path&);
 // Target must be the same authored scene and app-controlled environment.
 void play(Window&)const;
};
}
