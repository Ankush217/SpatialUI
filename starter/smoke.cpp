#include <SpatialUI/App.hpp>
#include <SpatialUI/Glass/Testing.hpp>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string_view>

int main(int argc,char** argv) {
    namespace G=spatialui::glass;
    namespace S=spatialui::tensor;
    namespace T=G::testing;
    namespace fs=std::filesystem;
    try {
        auto assetDir=G::Runtime::executableDirectory(argv[0]);
        for(auto file : {"Inter.ttf","fonts/NotoSansBengali-Regular.ttf",
                         "spatialui-shaders/tensor/ui.comp.spv",
                         "spatialui-shaders/tensor/ui-liquid.frag.spv",
                         "spatialui-shaders/tensor/viewport.comp.spv"})
            T::expect(fs::is_regular_file(assetDir/file),"Missing installed runtime resource");

        spatialui::App app("SpatialUI SDK Smoke");
        auto title=app.label("Hello");
        app.setText(title,"Ready");
        T::expect(app.text(title)=="Ready","Pre-open caption update failed");
        auto field=app.input("Name");
        int clicks=0,rawClicks=0;
        auto button=app.button("Apply",[&]{
            ++clicks;
            app.setText(title,app.text(field));
        });
        auto raw=app.scene().add(S::recipe::button({692,540,145,54,25},app.scene().text("Raw tensor"),987));
        app.onClick(raw,[&]{++rawClicks;});
        T::expect(app.scene().authored(button).at(S::Row::material,0)==float(S::Material::liquidGlass),
                  "High-level button is not a Liquid Glass tensor");

        if(argc>1&&std::string_view(argv[1])=="--check-package") {
            std::cout<<"PASS: installed fonts and Vulkan shaders, simple and raw scene authoring\n";
            return 0;
        }

        if(argc>1&&std::string_view(argv[1])=="--validate")app.graphics().validation=true;
        auto frame=[&](G::Input input={}){
            for(int i=0;i<120;++i)if(app.frame(input))return;
            throw std::runtime_error("No SDK frame");
        };
        frame();
        auto click=[&](float x,float y){
            frame({-1,G::Pointer::press,x,y,1.f/60.f});
            frame({-1,G::Pointer::release,x,y,1.f/60.f});
        };
        auto position=app.window().solved(field);
        click(position.x,position.y);
        T::expect(app.window().editing()==field,"SDK text entry did not begin");
        app.window().selectText(0,app.text(field).size());
        app.window().insertText("Hello from the SDK");
        position=app.window().solved(button);
        frame({-1,G::Pointer::press,position.x,position.y,1.f/60.f});
        frame({-1,G::Pointer::release,12,12,1.f/60.f});
        T::expect(clicks==0,"Release outside should cancel the click");
        click(position.x,position.y);
        T::expect(clicks==1&&app.text(title)=="Hello from the SDK"&&!app.window().editing(),
                  "Click should apply input text and preserve the same caption");
        T::expect(app.window().requestFocus(button),"SDK button is not focusable");
        frame({102});
        T::expect(clicks==2,"Keyboard could not activate SDK button");
        click(692,540);
        T::expect(rawClicks==1,"Raw Tensor action failed under the same SDK event loop");
        T::expect(app.window().validationErrors()==0,"Vulkan validation errors");
        app.quit();
        T::expect(app.run()==0&&app.closed(),"Quit did not stop the SDK loop");
        std::cout<<"PASS: Vulkan draw, pointer cancel/click, keyboard, input, caption, and raw Tensor action\n";
    } catch(const std::exception& e) {
        std::cerr<<e.what()<<'\n';
        return 1;
    }
}
