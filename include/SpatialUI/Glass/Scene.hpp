#pragma once
#include "Runtime.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
namespace spatialui::glass {
struct Point {float x,y;};
struct Rect {float x,y,width,height;};  // top-left origin in an 860x720 logical scene
enum class Theme : uint32_t {aurora, tidal, ember, iris};
enum class Tone : uint32_t {normal, accent, primary};
enum class Align : uint32_t {left, center, right};
enum class Key : int {none=-1, tab=100, backTab, activate, cancel, one=110, two, three, four, five, six, seven, eight, nine};
using NodeId=uint32_t;  // 1-based. Zero means no node.
using ActionId=uint32_t;  // Zero is reserved.
struct SceneOptions { Theme theme=Theme::aurora; bool reducedMotion=false; bool themeControls=true; };
class Scene {
 friend class Window;
 std::vector<uint32_t> nodes_;
 SceneOptions options_;
 NodeId add(Rect rect,float radius,uint32_t kind,Tone tone,ActionId,Key,std::string_view,float size,Align);
public:
 explicit Scene(SceneOptions options={}):options_(options){}
 NodeId panel(Rect,float radius=32.f);
 NodeId label(Point baseline,std::string_view,float size=18.f,Tone=Tone::normal,Align=Align::left);
 NodeId button(Rect,std::string_view,ActionId,Key shortcut=Key::none,Tone=Tone::normal,float size=17.f,float radius=16.f);
 void setText(NodeId,std::string_view);
 void setEnabled(NodeId,bool);
 static constexpr std::size_t maxNodes=48;
 static constexpr std::size_t maxTextBytes=39;
};
struct Settings {
 std::filesystem::path assets; // Runtime::executableDirectory(argv[0]) for a packaged app
 std::string title="SpatialUI Glass";
 bool validation=false;
};
struct Interaction {
 NodeId hover=0,pressed=0,focus=0;
 Theme theme=Theme::aurora;
 bool reducedMotion=false;
 float motionAmount=0.f;
};
class Window {
 Scene scene_;
 Runtime runtime_;
 bool consumed_=true;
 void uploadNode(NodeId);
public:
 Window(Settings,Scene);
 bool frame(std::optional<Input> input={},const std::filesystem::path& capture={});
 [[nodiscard]] bool closed() const;
 void resize(int width,int height);
 void setText(NodeId,std::string_view);
 void setEnabled(NodeId,bool);
 [[nodiscard]] std::optional<ActionId> takeAction();
 [[nodiscard]] Interaction interaction();
 [[nodiscard]] float emphasis(NodeId);
 [[nodiscard]] float themeWeight(Theme);
 [[nodiscard]] int validationErrors() const;
};
}
