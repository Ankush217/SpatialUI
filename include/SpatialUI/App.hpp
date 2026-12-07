#pragma once

#include <SpatialUI/Tensor/Recipes.hpp>
#include <array>
#include <memory>

namespace spatialui {
using Widget=tensor::Id;
using Material=tensor::Material;
using Bounds=tensor::recipe::Bounds;

// A small, optional layer over the same Tensor Scene and Window. Every widget
// handle is the actual Tensor ID. Build widgets before the first frame.
class App {
public:
 using Click=std::function<void()>;
 explicit App(std::string title="SpatialUI",
              tensor::Options sceneOptions={0,false,{},false});

 Widget label(std::string_view, float size=20, std::optional<Bounds> bounds={});
 Widget button(std::string_view, Click,
               Material=Material::liquidGlass, std::optional<Bounds> bounds={});
 Widget input(std::string_view initial={}, std::optional<Bounds> bounds={});
 Widget panel(Bounds, Material=Material::glass);
 void onClick(Widget, Click); // also works for actionable tensors added directly

 void setText(Widget,std::string_view);
 [[nodiscard]] std::string_view text(Widget)const;
 void open();
 bool frame(std::optional<glass::Input> input={},const std::filesystem::path& capture={});
 int run();
 void quit() noexcept {stop_=true;}
 [[nodiscard]] bool closed()const;

 // Advanced access: scene/config before open; window after open.
 tensor::Scene& scene();
 glass::Config& graphics();
 tensor::Window& window();
private:
 struct Control {tensor::Text caption{};Click click;bool editable=false;};
 std::array<Control,tensor::Scene::maxElements+1> controls_{};
 glass::Config config_;
 std::optional<tensor::Scene> scene_;
 std::unique_ptr<tensor::Window> window_;
 float nextY_=190;
 bool stop_=false,framing_=false;
 Widget addText(std::string_view,float,float,std::optional<Bounds>,
                tensor::Role,Material,Click={});
 const Control& control(Widget)const;
};
}
