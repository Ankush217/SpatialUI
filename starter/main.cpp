#include <SpatialUI/App.hpp>

int main() {
    spatialui::App app("Hello SpatialUI");
    app.label("Hello, SpatialUI!", 38);
    auto message = app.label("Try the Liquid Glass button.");
    app.button("Click me", [&] { app.setText(message, "You clicked a SpatialUI tensor."); });
    return app.run();
}
