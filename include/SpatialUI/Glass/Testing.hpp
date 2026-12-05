#pragma once
#include "Runtime.hpp"
#include <stdexcept>
#include <string>
#include <utility>
namespace spatialui::glass::testing {
inline void expect(bool passed, const char* message) {
 if (!passed) throw std::runtime_error(std::string("Glass test: ")+message);
}
// Use with either the low-level Runtime or the declarative Window. Dispatches
// through the same GPU pipeline, rather than mutating hover or action state.
template<class Window> void step(Window& w, Input input={}) {
 if(input.delta<=0)input.delta=1.f/60.f;
 for(int i=0;i<100&&!w.closed();++i) if(w.frame(input))return;
 throw std::runtime_error("Glass test: no frame was presented");
}
template<class Window> void click(Window& w,float x,float y) {
 step(w,Input{-1,Pointer::press,x,y});
 step(w,Input{-1,Pointer::release,x,y});
}
}
