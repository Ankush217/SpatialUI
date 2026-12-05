#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace spatialui::tensor::color {
struct RGB {float r=0,g=0,b=0;};
struct Lab {float L=0,a=0,b=0;};
inline float linear(float x){return x<=.04045f?x/12.92f:std::pow((x+.055f)/1.055f,2.4f);}
inline float encoded(float x){return x<=.0031308f?12.92f*x:1.055f*std::pow(x,1.f/2.4f)-.055f;}
inline float luminance(RGB c){return .2126f*linear(c.r)+.7152f*linear(c.g)+.0722f*linear(c.b);}
inline float contrast(RGB a,RGB b){
 const auto x=luminance(a),y=luminance(b);return (std::max(x,y)+.05f)/(std::min(x,y)+.05f);
}
inline RGB readableInk(RGB background){
 return contrast(background,{})>=contrast(background,{1,1,1})?RGB{}:RGB{1,1,1};
}
inline bool valid(RGB c){
 return c.r>=0&&c.r<=1&&c.g>=0&&c.g<=1&&c.b>=0&&c.b<=1;
}
inline RGB linearSRGB(Lab c){
 float l=c.L+.3963377774f*c.a+.2158037573f*c.b;
 float m=c.L-.1055613458f*c.a-.0638541728f*c.b;
 float s=c.L-.0894841775f*c.a-1.2914855480f*c.b;
 l=l*l*l;m=m*m*m;s=s*s*s;
 return {4.0767416621f*l-3.3077115913f*m+.2309699292f*s,
         -1.2684380046f*l+2.6097574011f*m-.3413193965f*s,
         -.0041960863f*l-.7034186147f*m+1.7076147010f*s};
}
struct Swatch { Lab requested,displayed; RGB rgb; bool mapped; };
// Compress chroma towards neutral along the same OKLab hue, preserving lightness.
inline Swatch swatch(Lab requested){
 if(!(requested.L>=0&&requested.L<=1&&std::abs(requested.a)<=.5f&&std::abs(requested.b)<=.5f))
  throw std::invalid_argument("OKLab coordinate outside supported volume");
 auto lab=requested;auto rgb=linearSRGB(lab);
 const bool mapped=!valid(rgb);
 if(mapped){
  float lo=0,hi=1;
  for(int i=0;i<22;++i){
   float mid=(lo+hi)*.5f;
   if(valid(linearSRGB({lab.L,requested.a*mid,requested.b*mid})))lo=mid;else hi=mid;
  }
  lab.a*=lo;lab.b*=lo;rgb=linearSRGB(lab);
 }
 return {requested,lab,{encoded(std::clamp(rgb.r,0.f,1.f)),encoded(std::clamp(rgb.g,0.f,1.f)),encoded(std::clamp(rgb.b,0.f,1.f))},mapped};
}

using FieldId=uint32_t;
inline constexpr unsigned maxFields=32,maxStops=16;
enum class Axis:uint32_t { surfaceU,surfaceV,worldZ,time,parameter };
enum class Repeat:uint32_t { clamp,repeat,mirror };
struct Stop {float t;RGB rgb;};
// Surface coordinates run 0–1. worldZ is in scene units; time is in motion-aware seconds.
// A parameter field uses phase as its raw coordinate. Other axes add phase to the source.
struct Field {
 Axis axis=Axis::surfaceU;
 std::vector<Stop> stops;
 float first=0,last=1,phase=0;
 Repeat repeat=Repeat::clamp;
 bool autoInk=true;
};
inline void validate(const Field& f){
 auto bound=[](float v){return std::isfinite(v)&&std::abs(v)<=10000;};
 if(unsigned(f.axis)>4||unsigned(f.repeat)>2||f.stops.empty()||f.stops.size()>maxStops||
    !bound(f.first)||!bound(f.last)||!bound(f.phase)||!(f.first<f.last))throw std::invalid_argument("Invalid color field");
 float previous=-1;
 for(auto stop:f.stops){
  if(!(stop.t>=0&&stop.t<=1&&stop.t>previous)||!valid(stop.rgb))throw std::invalid_argument("Invalid or unordered color stop");
  previous=stop.t;
 }
}
inline RGB sample(const Field& f,float source){
 validate(f);
 if(!std::isfinite(source))throw std::invalid_argument("Invalid color field coordinate");
 float t=((f.axis==Axis::parameter?0.f:source)+f.phase-f.first)/(f.last-f.first);
 switch(f.repeat){
 case Repeat::clamp:t=std::clamp(t,0.f,1.f);break;
 case Repeat::repeat:t-=std::floor(t);break;
 case Repeat::mirror:t-=2*std::floor(t*.5f);t=1-std::abs(1-t);break;
 }
 RGB result=f.stops.front().rgb;
 for(std::size_t i=1;i<f.stops.size();i++){
  const auto a=f.stops[i-1], b=f.stops[i];
  float u=std::clamp((t-a.t)/(b.t-a.t),0.f,1.f);
  result={std::lerp(a.rgb.r,b.rgb.r,u),std::lerp(a.rgb.g,b.rgb.g,u),std::lerp(a.rgb.b,b.rgb.b,u)};
  if(t<=b.t)break;
 }
 return result;
}
}
