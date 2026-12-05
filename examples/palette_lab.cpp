#include "SpatialUI/Tensor/ColorVolume.hpp"
#include <cstdio>
#include <iostream>

using namespace spatialui::tensor;
namespace R=spatialui::tensor::recipe;
namespace K=spatialui::tensor::color;
namespace G=spatialui::glass;

static float uiX=677;
static std::string hex(K::RGB c){
 char buf[8];std::snprintf(buf,sizeof(buf),"#%02X%02X%02X",unsigned(std::lround(c.r*255)),unsigned(std::lround(c.g*255)),unsigned(std::lround(c.b*255)));return buf;
}
int main(int argc,char** argv){
 try{
  int frames=0;bool validate=false,trace=false,flat=false,motion=false;
  std::filesystem::path capture;
  for(int i=1;i<argc;i++){
   const std::string a=argv[i];
   if(a=="--validate")validate=true;
   else if(a=="--flat")flat=true;
   else if(a=="--reduce-motion")motion=true;
   else if(a=="--trace")trace=true;
   else if(a=="--frames"&&i+1<argc)frames=std::stoi(argv[++i]);
   else if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else if(a=="--help"){std::cout<<"Palette Lab: 1 toggles slice, 2/3 selects lighter/darker layers, 4 pins current swatch, 5 clears pins, 6 rotates, 7 toggles motion. Drag a swatch, or use Tab and Enter. Click a pin to use it as the preview background. Ctrl+Q quits.\n";return 0;}
   else throw std::invalid_argument("Unknown option: "+a);
  }
  if(frames<0||(!capture.empty()&&!frames))throw std::invalid_argument("Expected positive frame count for capture");
  Scene scene({1,motion,{},false});
  auto pin=[&](Element e){set(e,field::pinned,1);return scene.add(e);};
  auto label=[&](float x,float y,float w,std::string_view t,float size,Align align=Align::left){
   auto text=scene.text(t);return std::pair{pin(R::label({x,y,w,size+13,85},text,size,align)),text};
  };
  label(279,77,420,"Palette Lab",36);
  label(280,119,422,"SPATIALUI   /   OKLAB COLOR VOLUME",13);
  auto viewName=label(282,158,423,"VOLUME   /   LIGHTNESS ON Z",16);
  label(289,556,432,"X: green to red  /  Y: blue to yellow",14);
  label(289,582,432,"Drag a swatch to move it. Scroll or press 2 / 3 for layers.",12);
  auto coords=label(280,611,422,"",13);
  auto side=R::panel({uiX,354,294,483,38},Material::opaque);set(side,field::radius,22);pin(side);
  label(uiX,143,242,"Live palette preview",21);
  label(uiX,173,242,"ACTIVE SWATCH  /  PINNED BACKGROUND",10);
  auto preview=pin(R::panel({uiX,251,244,127,62},Material::solidColor));
  auto text=R::label({uiX,234,211,43,91},scene.text("Aa  Sample title"),24,Align::left);set(text,field::tint,1);auto textId=pin(text);
  auto body=R::label({uiX,270,211,30,91},scene.text("Readable text uses both color and labels."),12,Align::left);set(body,field::tint,1);auto bodyId=pin(body);
  auto ratio=label(uiX,332,244,"",15);
  auto info=label(uiX,365,244,"",12);
  label(uiX,404,244,"PINNED  /  CLICK TO TRY AS BACKGROUND",10);
  std::array<Id,3> pinIds{};
  std::array<Text,3> pinText{};
  for(unsigned i=0;i<3;++i){
   pinText[i]=scene.text("Empty");
   auto chip=R::button({599.f+78*i,444,72,43,88},pinText[i],320+i,Material::opaque);set(chip,field::fontSize,11);set(chip,field::radius,7);pinIds[i]=pin(chip);
  }
  label(uiX,490,244,"FIELD ON A SURFACE  /  GENERATED DATA",10);
  K::Field pulse{K::Axis::time,{{0,{.096f,.28f,.42f}},{.54f,{.2f,.72f,.66f}},{1,{.92f,.68f,.38f}}},0,5,0,K::Repeat::mirror};
  const auto pulseId=scene.colorField(pulse);
  const auto gradientId=scene.colorField({K::Axis::surfaceU,{{0,{.1f,.2f,.3f}},{1,{.16f,.52f,.73f}}}});
  K::Field gradient{K::Axis::surfaceU,{{0,{.1f,.2f,.3f}},{1,{.16f,.52f,.73f}}}};
  auto data=R::panel({uiX,522,244,32,82},Material::opaque);set(data,field::radius,7);K::bind(data,gradientId);pin(data);
  auto timed=R::panel({uiX,564,244,34,82},Material::opaque);set(timed,field::radius,7);K::bind(timed,pulseId);
  set(timed,field::caption,float(scene.text("Time field   /   7 freezes motion")));set(timed,field::fontSize,11);pin(timed);
  const std::array<std::string_view,7> actions{"1  Volume/Slice","2  Darker","3  Lighter","4  Pin swatch","5  Clear pins","6  Turn volume","7  Motion"};
  for(unsigned i=0;i<actions.size();++i){
   auto button=R::button({132.f+i*99,661,92,37,112},scene.text(actions[i]),1+i,Material::neutral);
   set(button,field::fontSize,11);set(button,field::shortcut,float(110+i));set(button,field::retainFocus,1);set(button,field::radius,9);pin(button);
  }
  std::array<K::Lab,27> points;
  const std::array<float,3> levels{.34f,.58f,.82f};
  for(unsigned l=0;l<3;++l)for(unsigned y=0;y<3;++y)for(unsigned x=0;x<3;++x)
   points[l*9+y*3+x]={levels[l],(float(x)-1)*.125f,(1-float(y))*.112f};
  K::Volume volume(scene,{287,355,0,265,820,65,42},points);
  Window w({G::Runtime::executableDirectory(argv[0]),"SpatialUI | Palette Lab","tensor",{},validate,false},std::move(scene));
  std::array<std::optional<K::RGB>,3> saved{};
  std::size_t next=0,bgSlot=0;
  auto selected=volume.entries()[13].id;
  w.select(selected);
  int layer=1,spin=0;Id captured=0;
  K::Lab dragBase{};
  bool refresh=true;
  auto view=[&]{
   const std::array<Camera,3> cameras{{{.61f,-.37f,1},{-.56f,-.28f,1},{.35f,.44f,1}}};
   w.setFlat(flat);
   Views views{cameras[spin]};if(flat){float q=levels[layer];views.first=volume.slab(q-.07f,q+.07f);}
   w.setViews(views);
   char b[60];std::snprintf(b,sizeof(b),"%s   /   L = %.2f%s",flat?"FLAT SLICE":"VOLUME",double(levels[layer]),flat?"":"  (SLICE READY)");
   w.setCaption(viewName.second,b);
  };
  auto hideOrShow=[&]{
   const auto s=volume.value(selected);
   const K::RGB background=saved[bgSlot].value_or(K::RGB{.065f,.09f,.13f});
   auto e=w.authored(preview);K::paint(e,background);w.write(preview,e);
   std::array<Edit,2> edits{};
   unsigned i=0;
   for(Id id:{textId,bodyId}){auto label=w.authored(id);set(label,field::red,s.rgb.r);set(label,field::green,s.rgb.g);set(label,field::blue,s.rgb.b);edits[i++]={id,label};}
   w.apply(edits);
   float r=K::contrast(s.rgb,background);
   char buf[100];std::snprintf(buf,sizeof(buf),"%.2f : 1   /   %s",double(r),r>=4.5f?"PASS NORMAL TEXT":r>=3.f?"LARGE TEXT ONLY":"LOW CONTRAST");
   w.setCaption(ratio.second,buf);
   w.setCaption(info.second,hex(s.rgb)+" on "+hex(background));
   std::snprintf(buf,sizeof(buf),"a %+.2f    b %+.2f     L %.2f     %s",double(s.requested.a),double(s.requested.b),double(s.requested.L),s.mapped?"CHROMA MAPPED":"IN sRGB GAMUT");
   w.setCaption(coords.second,buf);
   gradient.stops={{0,background},{.3f,s.rgb},{.52f,background},{.66f,s.rgb},{1,background}};
   w.setColorField(gradientId,gradient);
   for(unsigned i=0;i<saved.size();++i){
    auto chip=w.authored(pinIds[i]);
    if(saved[i])K::paint(chip,*saved[i]);else set(chip,field::material,float(Material::opaque));
    w.write(pinIds[i],chip);w.setCaption(pinText[i],saved[i]?hex(*saved[i]):"Empty");
   }
   refresh=false;
  };
  auto stepLayer=[&](int d){
   layer=std::clamp(layer+d,0,2);
   if(flat){
    auto current=volume.value(selected).requested;
    if(std::abs(current.L-levels[layer])>.02f){
     auto all=volume.entries();
     Id best=all[layer*9+4].id;float minimum=100;
     for(const auto c:all)if(std::abs(c.color.L-levels[layer])<.02f){
      auto x=c.color.a-current.a,y=c.color.b-current.b;float h=x*x+y*y;
      if(h<minimum){minimum=h;best=c.id;}
     }
     selected=best;w.select(selected);refresh=true;
    }
   }
   view();
  };
  view();hideOrShow();
  for(int i=0;!w.closed()&&(!frames||i<frames);){
   if(!w.frame({},i+1==frames?capture:std::filesystem::path{}))continue;
   ++i;
   if(auto a=w.takeAction()){
    if(a->code==1){flat=!flat;stepLayer(0);}
    else if(a->code==2||a->code==3)stepLayer(a->code==2?-1:1);
    else if(a->code==4){saved[next]=volume.value(selected).rgb;bgSlot=next;next=(next+1)%saved.size();refresh=true;}
    else if(a->code==5){saved={};next=bgSlot=0;refresh=true;}
    else if(a->code==6){spin=(spin+1)%3;flat=false;view();}
    else if(a->code==7){motion=!motion;w.setReducedMotion(motion);}
    else if(a->code>=320&&a->code<323&&saved[a->code-320]){bgSlot=a->code-320;refresh=true;}
    else if(volume.has(a->tensor)){
     selected=a->tensor;w.select(selected);refresh=true;
     auto points=volume.value(selected).requested;
     for(int j=0;j<3;++j)if(std::abs(points.L-levels[j])<.02f)layer=j;
     view();
    }
   }
   const auto input=w.lastInput();
   if(input.scrollY!=0&&input.x<500&&input.y>177&&input.y<548){flat=true;stepLayer(input.scrollY>0?1:-1);}
   auto pointer=w.pointer();Id source=pointer.active?pointer.active:pointer.released;
   if(volume.has(source)){
    if(captured!=source){captured=source;dragBase=volume.value(source).requested;}
    if(pointer.dragging){
     auto newLab=volume.drag(dragBase,pointer);
     auto old=volume.value(source).requested;
     if(std::abs(newLab.a-old.a)+std::abs(newLab.b-old.b)>.0004f){
      volume.move(w,source,newLab);selected=source;w.select(selected);refresh=true;
     }
    }
   }
   if(!pointer.active)captured=0;
   if(refresh)hideOrShow();
  }
  if(trace)std::cout<<"palette "<<hex(volume.value(selected).rgb)<<" layer="<<layer<<" flat="<<flat<<" pins="<<bool(saved[0])+bool(saved[1])+bool(saved[2])<<" preview="<<w.caption(ratio.second)<<"\n";
  return w.validationErrors()?1:0;
 }catch(const std::exception& e){std::cerr<<"SpatialPaletteLab: "<<e.what()<<"\n";return 1;}
}
