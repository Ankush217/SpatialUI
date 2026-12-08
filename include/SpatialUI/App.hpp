#pragma once

#include <SpatialUI/Tensor/Recipes.hpp>
#include <unordered_map>
#include <memory>

namespace spatialui {
using Widget=tensor::Id;
using Material=tensor::Material;
using Bounds=tensor::recipe::Bounds;

// A small, optional layer over the same Tensor Scene and Window. Every widget
// handle is the actual Tensor ID. Add widgets before or after the first frame.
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
 Widget image(const std::filesystem::path&,Bounds,tensor::image::Fit=tensor::image::Fit::contain);
 Widget image(tensor::image::Pixels,Bounds,tensor::image::Fit=tensor::image::Fit::contain);
 void remove(Widget); // requires an open window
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
 struct Control {
  tensor::Text caption{};Click click;bool editable=false;
  tensor::image::Id source{};
  std::optional<std::pair<float,float>> column;
 };
 std::unordered_map<Widget,Control> controls_;
 glass::Config config_;
 std::optional<tensor::Scene> scene_;
 std::unique_ptr<tensor::Window> window_;
 bool stop_=false,framing_=false;
 Widget addText(std::string_view,float,float,std::optional<Bounds>,
                tensor::Role,Material,Click={});
 const Control& control(Widget)const;
};
}
