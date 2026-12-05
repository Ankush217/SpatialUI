#pragma once
#include "Scene.hpp"
namespace spatialui::tensor::layout {
inline Element& relate(Element& child,Id parent,Anchor x,Anchor y,float padX=0,float padY=0){
 set(child,field::parent,float(parent));set(child,field::layoutKind,float(Layout::related));
 set(child,field::anchorX,float(x));set(child,field::anchorY,float(y));set(child,field::padX,padX);set(child,field::padY,padY);
 return child;
}
inline Element& slot(Element& child,Id frame,Layout mode,unsigned index,unsigned columns,
                     unsigned rows,float gapX=0,float gapY=0,float inset=0,float fitX=1,float fitY=1){
 set(child,field::parent,float(frame));set(child,field::layoutKind,float(mode));set(child,field::slot,float(index));
 set(child,field::columns,float(columns));set(child,field::rows,float(rows));set(child,field::gapX,gapX);
 set(child,field::gapY,gapY);set(child,field::inset,inset);set(child,field::fitX,fitX);set(child,field::fitY,fitY);
 return child;
}
}
