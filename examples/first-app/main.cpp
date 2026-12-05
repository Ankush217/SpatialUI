#include <SpatialUI/Tensor/Recipes.hpp>
#include <exception>
#include <iostream>
#include <string>
#include <string_view>
#include <utility>

int main(int argc, char** argv) {
    using namespace spatialui::tensor;
    namespace glass = spatialui::glass;
    namespace ui = spatialui::tensor::recipe;

    try {
        const bool smoke = argc == 2 && std::string_view(argv[1]) == "--smoke-test";
        Scene scene;
        auto add = [&](Element element) {
            set(element, field::pinned, 1);
            return scene.add(element);
        };
        const auto count = scene.text("Clicks: 0");
        add(ui::panel({430, 350, 420, 250, 0}, Material::glass));
        add(ui::label({430, 271, 340, 48, 2}, scene.text("Hello, SpatialUI"), 31));
        add(ui::label({430, 332, 310, 35, 2}, count, 21));
        add(ui::button({430, 410, 185, 48, 3}, scene.text("Count a click"), 1));

        Window window({glass::Runtime::executableDirectory(argv[0]),
                       "First Spatial App", "tensor"}, std::move(scene));

        unsigned clicks = 0;
        auto update = [&] {
            if (auto action = window.takeAction(); action && action->code == 1) {
                window.setCaption(count, "Clicks: " + std::to_string(++clicks));
            }
        };
        if (smoke) {
            window.frame();
            glass::Input pointer{};
            pointer.x = 430;
            pointer.y = 410;
            pointer.mouse = glass::Pointer::press;
            window.frame(pointer);
            pointer.mouse = glass::Pointer::release;
            window.frame(pointer);
            update();
            const bool ok = clicks == 1 && window.caption(count) == "Clicks: 1";
            std::cout << (ok ? "PASS" : "FAIL") << ": first app button and caption\n";
            return ok ? 0 : 1;
        }
        while (!window.closed()) {
            if (window.frame()) update();
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
