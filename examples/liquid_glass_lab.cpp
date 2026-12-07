#include "SpatialUI/Tensor/Recipes.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include "SpatialUI/Tensor/Motion.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

using namespace spatialui::tensor;
namespace R=spatialui::tensor::recipe;
namespace G=spatialui::glass;
namespace C=spatialui::tensor::color;
namespace T=spatialui::glass::testing;
namespace fs=std::filesystem;
constexpr float scale=720.f/617.f;
constexpr float gx(float x){return 430+(x-474)*scale;}
constexpr float gy(float y){return 360+(y-308.5f)*scale;}
struct Rect {float x,y,w,h;};
static R::Bounds bounds(Rect r,float z){return {gx(r.x+r.w*.5f),gy(r.y+r.h*.5f),r.w*scale,r.h*scale,z};}
static void tint(Element& e,C::RGB c,float strength=1){
 set(e,field::red,c.r);set(e,field::green,c.g);set(e,field::blue,c.b);set(e,field::tint,strength);
}
static Element solid(Rect r,float z,C::RGB c,float corner){
 auto e=R::panel(bounds(r,z),Material::solidColor);tint(e,c);
 set(e,field::radius,scale*corner);return e;
}
struct Lab {
 Scene scene;
 Material glassMaterial;
 C::FieldId backdrop{},board{},whiteField{},blackField{},boltField{};
 Text startText{},selectText{},editable{},planText{},featureText{},primaryText{},countText{};
 Id whiteEdit{},switchCard{},toggleThumb{},featureCard{},mainColor{},spectralLeft{},spectralMid{};
 std::array<Id,3> tabs{};
 enum Code:unsigned{primary=1,edit,hideSecondary,choose,switchMode,plus,tabA,tabB,tabC,start,feature,icon,pro,colorMenu,leftCard};
 C::FieldId gradient(C::Axis axis,std::initializer_list<C::Stop> stops){
  C::Field f;f.axis=axis;f.stops=stops;f.autoInk=false;return scene.colorField(f);
 }
 void shade(Element& e,C::FieldId id){if(id)C::bind(e,id,1);}
 Id label(Rect r,float z,std::string_view value,float size,C::RGB ink={.025f,.035f,.042f},Align align=Align::left){
  auto e=R::label(bounds(r,z),scene.text(value),size*scale,align);
  tint(e,ink);return scene.add(e);
 }
 Id label(Rect r,float z,Text value,float size,C::RGB ink,Align align=Align::left){
  auto e=R::label(bounds(r,z),value,size*scale,align);
  tint(e,ink);return scene.add(e);
 }
 void control(Element& e,unsigned action,Text text=0,float font=18,Align align=Align::center){
  set(e,field::action,float(action));set(e,field::role,float(Role::button));
  set(e,field::caption,float(text));set(e,field::fontSize,font*scale);set(e,field::align,float(align));
  set(e,field::pressDepth,1.6f);
 }
 Id pill(Rect r,float z,float corner,Text text,unsigned action,C::RGB c,float font=17,C::FieldId fieldId=0,bool drop=false){
  auto e=solid(r,z,c,corner);shade(e,fieldId);control(e,action,text,font);
  if(drop)set(e,field::lighting,float(softShadow));
  return scene.add(e);
 }
 Id glass(Rect r,float z,float corner,C::RGB color,float spectrum,float detail,unsigned action=0){
  auto e=R::panel(bounds(r,z),glassMaterial);tint(e,color,spectrum);
  set(e,field::radius,corner*scale);
  set(e,field::materialDetail,detail);
  if(action)control(e,action);
  return scene.add(e);
 }
 void screw(float x,float y){
  auto e=solid({x-8,y-8,16,16},-98,{.65f,.69f,.74f},8);
  set(e,field::shape,float(Shape::ellipse));set(e,field::lighting,float(softShadow));scene.add(e);
  e=solid({x-7,y-7,13,13},-96,{.19f,.24f,.27f},6);
  set(e,field::shape,float(Shape::ellipse));shade(e,boltField);scene.add(e);
 }
 Lab(Material material,bool frozen):scene({0,frozen,{},false}),glassMaterial(material){
  backdrop=gradient(C::Axis::surfaceU,{{0,{.836f,.866f,.892f}},{.43f,{.804f,.827f,.863f}},
                   {.75f,{.724f,.745f,.792f}},{1,{.624f,.657f,.711f}}});
  board=gradient(C::Axis::surfaceU,{{0,{.876f,.894f,.911f}},{.38f,{.81f,.817f,.857f}},
                 {.72f,{.711f,.733f,.791f}},{1,{.641f,.669f,.723f}}});
  whiteField=gradient(C::Axis::surfaceV,{{0,{.95f,.955f,.963f}},{.75f,{.90f,.92f,.94f}},{1,{.85f,.88f,.915f}}});
  blackField=gradient(C::Axis::surfaceV,{{0,{.18f,.20f,.22f}},{.12f,{.099f,.107f,.116f}},
                      {.84f,{.085f,.090f,.098f}},{1,{.22f,.235f,.253f}}});
  boltField=gradient(C::Axis::surfaceV,{{0,{.72f,.75f,.78f}},{.32f,{.31f,.36f,.40f}},{1,{.17f,.21f,.24f}}});
  auto e=solid({-3,-3,954,623},-160,{.72f,.76f,.81f},0);shade(e,backdrop);scene.add(e);
  auto plateSide=gradient(C::Axis::surfaceV,{{0,{.92f,.94f,.965f}},{.30f,{.775f,.808f,.846f}},
      {.85f,{.61f,.665f,.719f}},{1,{.43f,.50f,.54f}}});
  e=solid({61,37,850,566},-132,{.79f,.82f,.86f},33);shade(e,plateSide);set(e,field::lighting,float(softShadow));scene.add(e);
  e=solid({63,40,846,558},-125,{.81f,.84f,.88f},31);shade(e,board);scene.add(e);
  const auto surfaceLight=gradient(C::Axis::surfaceV,{{0,{.94f,.951f,.971f}},
       {.58f,{.75f,.767f,.817f}},{1,{.46f,.481f,.547f}}});
  e=solid({63,40,846,558},-123,{.78f,.82f,.87f},31);
  shade(e,surfaceLight);set(e,field::opacity,.35f);scene.add(e);
  for(auto p:std::array<std::array<float,2>,4>{{{94,69},{881,68},{93,567},{880,566}}})screw(p[0],p[1]);

  glass({105,88,219,142},-10,38,{.76f,.81f,.87f},0,.86f);
  label({119,103,185,51},12,"Liquid Glass",25);
  primaryText=scene.text("Secondary");
  pill({123,173,183,49},18,25,0,primary,{.875f,.894f,.921f},16);
  label({132,177,132,42},20,primaryText,16,{.48f,.52f,.57f});
  label({269,176,29,42},21,"⌄",22,{.37f,.43f,.48f},Align::center);

  glass({368,85,224,147},-10,39,{.73f,.79f,.85f},0,.84f);
  label({383,104,154,49},12,"Secondary",22);
  pill({541,110,33,33},19,17,scene.text("−"),hideSecondary,{.875f,.898f,.923f},18);
  editable=scene.text("Text field");
  auto input=solid({384,169,192,50},18,{.915f,.926f,.941f},26);
  shade(input,whiteField);control(input,edit,editable,18,Align::left);
  set(input,field::role,float(Role::textField));whiteEdit=scene.add(input);
  mainColor=glass({636,85,232,146},-5,43,{.20f,.86f,.90f},1,.92f,colorMenu);
  vector::Draw chevron;
  chevron.move(-.82f,-.36f).line(-.09f,.37f)
         .curve({-.04f,.43f},{.04f,.43f},{.09f,.37f},4)
         .line(.82f,-.36f);
  auto menuMark=motion::path(bounds({808.7f,189.7f,23.8f,13.7f},18),scene.vectorPath(chevron.stroke(.155f)));
  C::paint(menuMark,{.98f,.88f,.98f});scene.add(menuMark);

  startText=scene.text("Start project");
  pill({108,259,215,58},-6,29,startText,start,{.096f,.10f,.11f},18,blackField,true);
  glass({368,259,141,59},-7,29,{.76f,.82f,.89f},0,.84f,choose);
  selectText=scene.text("Select");
  label({385,265,107,45},12,selectText,21,{},Align::left);
  pill({531,257,61,61},-7,31,0,icon,{.925f,.937f,.948f},26,whiteField,true);
  vector::Draw pin;
  pin.move(0,.89f).curve({.37f,.53f},{.92f,.25f},{.92f,-.13f},7)
     .curve({.89f,-.62f},{.49f,-.88f},{0,-.88f},7)
     .curve({-.49f,-.88f},{-.89f,-.62f},{-.89f,-.13f},7)
     .curve({-.89f,.24f},{-.32f,.57f},{0,.89f},7).move(0,.89f).line(.24f,.1f);
  auto mark=motion::path(bounds({549,275,24,24},14),scene.vectorPath(pin.stroke(.11f)));
  C::paint(mark,{.075f,.10f,.12f});scene.add(mark);

  switchCard=glass({637,263,102,55},-6,28,{.72f,.80f,.86f},0,.47f,switchMode);
  label({644,269,89,42},12,"Switch",20,{.02f,.032f,.04f},Align::center);
  glass({768,263,97,55},-6,28,{.72f,.80f,.86f},0,.52f,plus);
  e=solid({775,272,38,38},11,{.922f,.927f,.937f},19);
  shade(e,whiteField);toggleThumb=scene.add(e);
  countText=scene.text("+");
  label({820,269,34,42},13,countText,32,{.02f,.026f,.04f},Align::center);

  tabs[0]=pill({636,347,77,41},-1,22,scene.text("Tabs"),tabA,{.931f,.934f,.951f},15,whiteField,true);
  tabs[1]=pill({713,347,75,41},-1,22,scene.text("Tabs"),tabB,{.20f,.23f,.27f},15,blackField,true);
  tabs[2]=glass({787,347,80,41},-1,22,{.77f,.82f,.89f},0,.56f,tabC);
  label({793,351,68,34},13,"Tant!",14,{.93f,.94f,.96f},Align::center);

  spectralLeft=glass({102,350,222,197},-5,44,{.24f,.39f,.94f},1,.96f,leftCard);
  spectralMid=glass({364,350,229,198},-5,44,{.95f,.36f,.72f},1,.96f,pro);
  planText=scene.text("Pro plan");
  label({389,425,146,51},15,planText,25,{.98f,.97f,.98f},Align::left);
  pill({534,377,35,35},18,18,0,icon,{.49f,.83f,.87f},19);
  vector::Draw key;
  key.move(.13f,-.76f).curve({.78f,-.79f},{.88f,-.06f},{.33f,.16f},7)
     .curve({-.08f,.32f},{-.41f,-.13f},{-.26f,-.46f},7).curve({-.18f,-.62f},{.03f,-.78f},{.13f,-.76f},5)
     .move(-.02f,.22f).line(-.58f,.76f).line(-.24f,.88f);
  auto keyMark=motion::path(bounds({543,387,16,16},20),scene.vectorPath(key.stroke(.12f)));
  C::paint(keyMark,{.16f,.47f,.51f});scene.add(keyMark);
  featureCard=glass({637,399,228,148},-5,35,{.38f,.35f,.66f},.29f,.78f,feature);
  label({651,410,118,31},13,"Tabs card",12,{.97f,.971f,.98f},Align::left);
  label({649,426,159,41},14,"Feature fan",21,{.98f,.98f,.99f},Align::left);
  label({820,410,30,31},14,"···",14,{.44f,.47f,.63f},Align::center);
  featureText=scene.text("Profile");
  pill({653,481,196,47},17,24,featureText,feature,{.924f,.924f,.941f},17,whiteField);
 }
};

struct State {
 bool started=false,selected=false,toggled=false,secondary=true,featureOpened=false,proOpen=false,iconOpen=false;
 unsigned option=0,added=0,tab=1,accent=0;
 void act(Window& w,Lab const& m,unsigned action){
  auto moveThumb=[&]{
   auto thumb=w.authored(m.toggleThumb);
   set(thumb,field::x,gx(toggled?837:794));
   w.write(m.toggleThumb,thumb);
  };
  switch(action){
   case Lab::primary:{
    constexpr std::array names{"Secondary","Studio","Preview"};
    w.setCaption(m.primaryText,names[++option%names.size()]);break;
   }
   case Lab::edit:w.beginEdit(m.whiteEdit);break;
   case Lab::hideSecondary:{
    auto e=w.authored(m.whiteEdit);secondary=!secondary;set(e,field::opacity,secondary?1.f:0.f);w.write(m.whiteEdit,e);break;
   }
   case Lab::choose:selected=!selected;w.setCaption(m.selectText,selected?"Selected":"Select");break;
   case Lab::switchMode:{
    toggled=!toggled;auto e=w.authored(m.switchCard);tint(e,{.20f,.69f,.79f},toggled?.62f:0.f);
    w.write(m.switchCard,e);moveThumb();break;
   }
   case Lab::plus:w.setCaption(m.countText,std::to_string(++added));break;
   case Lab::tabA:case Lab::tabB:case Lab::tabC:{
    tab=action-Lab::tabA;
    for(unsigned i=0;i<2;++i){
     auto e=w.authored(m.tabs[i]);
     tint(e,i==tab?C::RGB{.20f,.23f,.27f}:C::RGB{.932f,.94f,.95f});
     C::bind(e,i==tab?m.blackField:m.whiteField);
     w.write(m.tabs[i],e);
    }
    auto e=w.authored(m.tabs[2]);tint(e,{.25f,.45f,.56f},tab==2?.55f:0.f);w.write(m.tabs[2],e);break;
   }
   case Lab::start:started=!started;w.setCaption(m.startText,started?"Project started":"Start project");break;
   case Lab::feature:featureOpened=!featureOpened;w.setCaption(m.featureText,featureOpened?"Profile opened":"Profile");break;
   case Lab::icon:{
    iconOpen=!iconOpen;auto e=w.authored(m.featureCard);
    tint(e,{.38f,.35f,.66f},iconOpen?.46f:.29f);w.write(m.featureCard,e);break;
   }
   case Lab::pro:proOpen=!proOpen;w.setCaption(m.planText,proOpen?"Plan active":"Pro plan");break;
   case Lab::colorMenu:case Lab::leftCard:{
    constexpr std::array<C::RGB,3> colors{{{.20f,.86f,.90f},{.24f,.39f,.94f},{.95f,.36f,.72f}}};
    const auto id=action==Lab::colorMenu?m.mainColor:m.spectralLeft;
    auto e=w.authored(id);tint(e,colors[++accent%colors.size()]);w.write(id,e);break;
   }
  }
 }
};

static void frame(Window& w,G::Input input={},const fs::path& capture={}){
 for(int retry=0;retry<90;++retry)if(w.frame(input,capture))return;
 throw std::runtime_error("Liquid Glass Lab did not render");
}

static G::Input pointer(G::Pointer phase,float x,float y,float dt=1.f/60.f){
 return {-1,phase,gx(x),gy(y),dt};
}

static void checkDroplet(Window& w,const Lab& lab){
 const Id card=lab.mainColor;
 auto step=[&](int n){for(int i=0;i<n;++i)frame(w,pointer(G::Pointer::move,755,230));};
 auto quiet=[&](const Sample& a,const Sample& b){
  return std::abs(a.y-b.y)<.03f&&std::abs(a.z-b.z)<.06f&&
         std::abs(a.width-b.width)<.08f&&std::abs(a.height-b.height)<.08f;
 };
 w.setReducedMotion(false);step(2);
 const auto rest=w.solved(card);
 // This pointer is just inside the nominal bottom edge, where the visible
 // glass contracts enough that a visual-only hit region would lose the click.
 frame(w,pointer(G::Pointer::press,755,230));
 T::expect(!w.takeAction(),"Liquid Glass activated before release");
 step(11);
 const auto pressed=w.solved(card);
 T::expect(pressed.z<rest.z-7.f&&pressed.y>rest.y+3.f,"Held glass did not sink into the UI");
 T::expect(pressed.width>rest.width*1.075f&&pressed.height<rest.height*.93f,"Held glass did not elongate");
 T::expect(w.hovered()==card,"Deforming glass lost its nominal hit area");
 frame(w,pointer(G::Pointer::release,755,230));
 const auto action=w.takeAction();
 T::expect(action&&action->tensor==card&&action->code==Lab::colorMenu,"Liquid Glass did not activate the original control on release");
 step(17);
 T::expect(w.solved(card).z>rest.z-.8f,"Glass spring did not rebound");
 step(65);
 T::expect(quiet(w.solved(card),rest),"Liquid Glass did not settle exactly onto the original pose");
 T::expect(!w.takeAction(),"Bounce replayed the click");

 frame(w,pointer(G::Pointer::press,755,230));
 frame(w,pointer(G::Pointer::release,755,230));
 T::expect(w.takeAction().has_value()&&w.solved(card).width>rest.width*1.003f,
           "A one-frame tap did not register or give the droplet momentum");
 step(75);
 frame(w,pointer(G::Pointer::press,755,230));
 frame(w,pointer(G::Pointer::release,725,52));
 T::expect(!w.takeAction(),"Releasing outside the stable footprint triggered a click");
 step(75);
 w.setReducedMotion(true);step(2);
 const auto flat=w.solved(card);
 frame(w,pointer(G::Pointer::press,755,230));step(11);
 T::expect(quiet(w.solved(card),flat),"Droplet moved with reduced motion enabled");
 frame(w,pointer(G::Pointer::release,755,230));
 T::expect(w.takeAction().has_value(),"Reduced motion blocked an ordinary glass click");
 std::cout<<"PASS: spring travel, squash and stretch, stable edge click, quick tap, cancel, and reduced motion\n";
}

static void captureDroplet(Window& w,const fs::path& out){
 fs::create_directories(out);
 constexpr float dt=1.f/30.f;
 for(int i=0;i<4;++i)frame(w,pointer(G::Pointer::move,752,155,dt));
 for(int i=0;i<57;++i){
  std::ostringstream name;name<<"drop-"<<std::setw(3)<<std::setfill('0')<<i<<".ppm";
  auto phase=i==12?G::Pointer::press:i==25?G::Pointer::release:G::Pointer::move;
  frame(w,pointer(phase,752,155,dt),out/name.str());
  (void)w.takeAction(); // Show the material returning, without changing the demo's palette.
 }
}

int main(int argc,char** argv){
 try{
  bool test=false,validated=false,clearBaseline=false;
  fs::path capture,gestureFrames;
  for(int i=1;i<argc;++i){
   std::string_view arg(argv[i]);
   if(arg=="--self-test")test=true;
   else if(arg=="--clear-baseline")clearBaseline=true;
   else if(arg=="--validate")validated=true;
   else if(arg=="--capture"&&i+1<argc)capture=argv[++i];
   else if(arg=="--gesture-frames"&&i+1<argc)gestureFrames=argv[++i];
   else throw std::invalid_argument("Use [--self-test] [--validate] [--clear-baseline] [--capture FILE.ppm] [--gesture-frames DIRECTORY]");
  }
  Lab lab(clearBaseline?Material::clearGlass:Material::liquidGlass,test||!capture.empty());
  G::Config cfg{G::Runtime::executableDirectory(argv[0]),"SpatialUI | Liquid Glass","tensor",{},validated};
  Window w(cfg,std::move(lab.scene));
  w.resize(948,617);
  State state;
  if(!gestureFrames.empty()){captureDroplet(w,gestureFrames);return w.validationErrors()!=0;}
  if(test||!capture.empty()){
   w.fixedDelta(1.f/60.f);
   for(int i=0;i<4;++i)frame(w);
   auto d=w.diagnostics().runtime;
   T::expect(d.width==948&&d.height==617,"Expected the reference 948x617 drawable framebuffer");
   if(!capture.empty())frame(w,{},capture);
   if(test){
    auto click=[&](float x,float y,unsigned expected){
     frame(w,{-1,G::Pointer::press,gx(x),gy(y),1.f/60.f});(void)w.takeAction();
     frame(w,{-1,G::Pointer::release,gx(x),gy(y),1.f/60.f});
     auto act=w.takeAction();
     T::expect(act&&act->code==expected,"Clicked control did not return its expected action");
     state.act(w,lab,act->code);
    };
    click(213,286,Lab::start);T::expect(w.caption(lab.startText)=="Project started","Primary button did not update");
    click(442,291,Lab::choose);T::expect(w.caption(lab.selectText)=="Selected","Select did not update");
    click(683,289,Lab::switchMode);T::expect(get(w.authored(lab.toggleThumb),field::x)==gx(837),"Switch thumb did not move");
    click(839,292,Lab::plus);T::expect(w.caption(lab.countText)=="1","Plus did not increment");
    click(669,365,Lab::tabA);T::expect(state.tab==0,"Tab selection did not update");
    click(753,500,Lab::feature);T::expect(w.caption(lab.featureText)=="Profile opened","Feature CTA did not update");
    click(469,193,Lab::edit);w.insertText(" edited");w.finishEdit();
    T::expect(w.caption(lab.editable)!="Text field","Text field did not accept a committed edit");
    if(!clearBaseline)checkDroplet(w,lab);
    T::expect(w.validationErrors()==0,"Vulkan validation reported errors");
    std::cout<<"PASS: Liquid Glass reference controls and text input at 948x617\n";
   }
   return 0;
  }
  while(!w.closed()){
   if(!w.frame())continue;
   if(const auto a=w.takeAction())state.act(w,lab,a->code);
  }
  return w.validationErrors()!=0;
 }catch(const std::exception& e){std::cerr<<"Liquid Glass Lab: "<<e.what()<<'\n';return 1;}
}
