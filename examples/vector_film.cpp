#include "SpatialUI/Tensor/Film.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include <array>
#include <cmath>
#include <iostream>

using namespace spatialui::tensor;
namespace V=vector;namespace F=field;namespace E=motion;
using RGB=color::RGB;
constexpr RGB navy{.046f,.071f,.165f}, teal{.23f,.77f,.80f}, milk{.92f,.95f,.99f};
constexpr RGB gold{1.f,.75f,.32f}, rust{.91f,.36f,.30f}, lilac{.54f,.56f,.87f};

static V::Path star(){
 V::Draw p;
 for(int i=0;i<10;++i){
  const auto angle=-1.570796f+i*.6283185f, radius=i%2?.44f:.96f;
  auto x=std::cos(angle)*radius,y=std::sin(angle)*radius;
  if(i==0)p.move(x,y);else p.line(x,y);
 }
 return p.close().fill();
}
static V::Path roof(){
 return V::Draw{}.move(-.97f,.9f).line(-.97f,-.26f).line(-.67f,-.79f)
 .line(-.43f,-.27f).line(-.18f,-.27f).line(.03f,-.92f).line(.31f,-.28f)
 .line(.46f,-.28f).line(.46f,-.64f).line(.58f,-.64f).line(.58f,-.29f)
 .line(.96f,-.29f).line(.96f,.9f).close().fill();
}
static V::Path trail(){
 return V::Draw{}.move(-.96f,-.2f).curve({-.45f,-.93f},{-.15f,.91f},{.27f,.27f})
 .curve({.52f,-.14f},{.69f,-.72f},{.97f,-.27f}).stroke(.033f);
}

int main(int argc,char** argv){
 try{
  film::Film f(45);
  const auto starPath=f.scene().vectorPath(star());
  const auto roofPath=f.scene().vectorPath(roof());
  const auto windPath=f.scene().vectorPath(trail());
  const auto wingPath=f.scene().vectorPath(V::Draw{}.move(-.87f,-.12f)
    .curve({-.37f,-.83f},{.63f,-.77f},{.90f,-.46f})
    .curve({.67f,.62f},{-.48f,.96f},{-.87f,-.12f}).fill());
  const auto kitePath=f.scene().vectorPath(V::Draw{}.move(0,-.92f).line(.88f,.02f)
    .line(.08f,.93f).line(-.88f,.02f).close().fill());

  auto sky=recipe::panel({430,360,900,744,-155},Material::solidColor);
  const auto twilight=f.scene().colorField({color::Axis::surfaceV,
    {{0,{.034f,.044f,.127f}},{.60f,{.14f,.20f,.40f}},{1,{.31f,.23f,.45f}}}});
  color::bind(sky,twilight);f.add(sky);
  const auto band=f.ellipse({427,596,1114,275,-144},{.31f,.25f,.49f});
  f.track(band,F::opacity,{{0,.49f},{18,.36f},{31,.09f},{45,.51f}});
  const auto moon=f.ellipse({661,159,114,114,-123},{.96f,.87f,.64f});
  f.move(moon,{{0,661,165},{16,704,203},{29,662,323},{38,664,212},{45,693,154}});
  const auto halo=f.ellipse({661,165,157,157,-127},{.32f,.38f,.56f});
  f.attach(halo,moon);f.track(halo,F::opacity,{{0,.45f},{24,.59f},{34,.34f},{45,.59f}});
  for(int j=0;j<24;++j){
   const float x=42.f+34.f*j,y=94.f+float((j*43)%187),size=j%5==0?4.f:2.4f;
   const auto dot=f.ellipse({x,y,size,size,-135},j%5==0?gold:milk);
   f.track(dot,F::opacity,{{0,.33f+float(j%4)*.12f},{20,.29f},{38,.73f},{45,.67f}});
  }
  const auto far=f.path({452,593,977,197,-90},roofPath,{.12f,.17f,.32f});
  const auto near=f.path({448,603,947,192,-40},roofPath,navy);
  f.move(far,{{0,452,593},{12,438,604},{18,404,690},{29,372,791},{39,446,603},{45,452,593}});
  f.move(near,{{0,448,603},{12,424,608},{18,364,758},{31,356,810},{39,414,620},{45,448,603}});
  for(int j=0;j<11;++j){
   const auto lamp=f.box({107.f+61.f*j,570.f+float((j*13)%32),8,12,-34},j%2?gold:rust,2);
   f.attach(lamp,near);f.track(lamp,F::opacity,{{0,.85f},{10,.64f},{15,.85f},{45,.85f}});
  }

  const auto courier=f.ellipse({158,501,49,59,23},teal);
  f.move(courier,{{0,158,501},{3,209,468},{6,269,500},{9,332,479},{12,342,489},
    {14.4f,412,392,E::Ease::out},{16.8f,503,276},{19,576,237},{21.2f,383,301,E::Ease::out},
    {23,482,406},{24.6f,613,285},{27,580,200},{31,644,225},{33,492,345},
    {35,406,423},{37,295,482},{39.5f,389,501,E::Ease::out},{45,403,500}});
  f.track(courier,F::roll,{{0,-.17f},{6,.07f},{12,-.10f},{15,-.47f},{19,.12f},
    {21.2f,-1.08f},{22.6f,.72f},{24.5f,-.33f},{29,.12f},{34,.54f},{39.5f,-.09f},{45,0}});
  for(auto item:std::array{f.ellipse({164,491,24,19,25},milk),
                          f.ellipse({170,491,8,8,26},navy),
                          f.path({144,514,43,21,27},wingPath,{.16f,.47f,.65f})})f.attach(item,courier);
  const auto scarf=f.path({130,503,48,17,21},windPath,rust);
  f.attach(scarf,courier);
  f.track(scarf,F::roll,{{0,.04f},{10,-.31f},{17,-.48f},{21,1.34f},{24,-.74f},{32,.21f},{45,-.04f}});

  const auto signal=f.path({373,489,35,35,29},starPath,gold);
  f.move(signal,{{0,373,489},{7.2f,375,485},{9.7f,365,458},{12,379,470},
    {14.4f,450,372},{17,543,263},{19.8f,586,219},{21.3f,450,340},
    {22.7f,529,469},{24.5f,620,265,E::Ease::out},{27,609,165},{30.5f,665,154},
    {32,691,110},{34.5f,704,118},{38,704,118},{45,704,118}});
  f.track(signal,F::roll,{{0,0},{7.2f,-.3f},{12,.4f},{18,1.8f},{23,4.5f},{30,5.7f},{39,6.1f},{45,6.1f}});
  f.track(signal,F::scale,{{0,.72f},{6,.78f},{10.1f,1.1f},{18,.90f},{23,.76f},{31,1.25f},{35,.62f},{45,.74f}});
  const auto shimmer=f.ellipse({373,489,65,65,28},{.47f,.35f,.29f});
  f.attach(shimmer,signal);f.track(shimmer,F::opacity,{{0,.41f},{12,.49f},{22,.25f},{32,.72f},{39,.48f},{45,.52f}});

  const auto kite=f.path({191,436,69,78,19},kitePath,lilac);
  f.attach(kite,courier);f.visible(kite,12.5f,29.9f,.7f);
  f.track(kite,F::roll,{{0,.23f},{16,.27f},{19,.39f},{21,-.7f},{24,.23f},{30,1.44f},{45,1.44f}});
  const auto spar=f.segment({191,405},{191,468},20,2.4f,milk);
  f.attach(spar,courier);f.visible(spar,12.5f,29.9f,.7f);
  const auto leash=f.segment({192,466},{155,503},20,1.9f,milk);
  f.attach(leash,courier);f.visible(leash,12.5f,29.9f,.7f);

  for(int j=0;j<5;++j){
   const auto gust=f.path({456,204.f+j*45.f,410.f+j*28.f,57.f+j*7.f,3.f+j},windPath,
     j%2?lilac:RGB{.60f,.75f,.94f});
   f.visible(gust,18.4f+j*.46f,24.4f+j*.37f,1.1f);
   f.move(gust,{{0,835,204.f+j*45.f},{18.5f,776,208.f+j*45.f},
     {21.1f,400,182.f+j*49.f,E::Ease::out},{24.7f,63,223.f+j*45.f},{45,-340,350}});
   f.track(gust,F::roll,{{0,-.03f},{20,.12f},{24,-.21f},{45,-.21f}});
  }

  const std::array<V::Point,6> points{{{704,118},{667,108},{634,137},{593,113},{563,151},{522,128}}};
  for(unsigned j=1;j<points.size();++j){
   const auto node=f.path({points[j].x,points[j].y,13+float(j%2)*3,13+float(j%2)*3,24},starPath,gold);
   f.visible(node,34.0f+j*.78f,45,0);
   f.track(node,F::opacity,{{0,0},{34.f+j*.78f,0},{34.55f+j*.78f,.86f},{45,1}});
   const auto link=f.segment(points[j-1],points[j],20,1.7f,{.80f,.65f,.54f});
   f.visible(link,34.3f+j*.78f,45,0);
   f.track(link,F::opacity,{{0,0},{34.3f+j*.78f,0},{34.9f+j*.78f,.65f},{45,.72f}});
  }

  const auto title=f.label({425,181,680,78,62},"POSTMARK",59,Align::center,milk);
  const auto subtitle=f.label({425,234,600,31,63},"A   M O O N L I T   D E L I V E R Y",15,Align::center,gold);
  f.visible(title,.4f,5.5f,.70f);f.visible(subtitle,1.1f,5.8f,.70f);
  const auto end=f.label({430,221,650,68,65},"DELIVERED",48,Align::center,milk);
  const auto seal=f.label({430,269,620,32,66},"One star. No return address.",17,Align::center,gold);
  f.visible(end,41.3f,45,.55f);f.visible(seal,42.1f,45,.55f);
  f.say(6.0f,9.3f,267,347,"COURIER","The sky dropped something.");
  f.say(9.5f,12.8f,558,374,"STAR","Do you know the way back?");
  f.say(13.1f,16.1f,250,234,"COURIER","Only the long way.");
  f.say(17.5f,20.7f,644,417,"STAR","Is the wind always this loud?");
  f.say(21.2f,24.9f,635,245,"COURIER","Hold on. I'll let it turn us.");
  f.say(26.0f,29.5f,286,211,"STAR","I can see my place from here.");
  f.say(30.0f,33.7f,239,319,"COURIER","Then this is your stop.");
  f.say(37.4f,40.5f,601,358,"STAR","Look up. I left the light on.");
  return std::move(f).run(argc,argv,"POSTMARK • SpatialUI Vector Film");
 }catch(const std::exception& e){std::cerr<<"POSTMARK: "<<e.what()<<'\n';return 1;}
}
