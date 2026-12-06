#version 450
#extension GL_EXT_control_flow_attributes : require
#define SCENE_QUAL readonly
#include "../glass/frame.glsl"
#include "tensor.glsl"
#include "color_field.glsl"
#include "../glass/material.glsl"
#include "../glass/typography.glsl"
layout(location=0) out vec4 result;
bool documentLine(int i){
 int token=int(lane(i,6,0));
 return token>0&&token<=TEXT_LIMIT&&(s[TEXT_ATLAS+(token-1)*328+6]&1u)!=0u;
}
vec4 caption(int i,vec2 uv){
 int token=int(lane(i,6,0));if(token<1||token>TEXT_LIMIT)return vec4(0);
 float size=lane(i,6,1);int p=TEXT_ATLAS+(token-1)*328;
 float y=size*.34,edge=glassRead(solvedAt(i)+3);
 if(abs(uv.y-y)>size)return vec4(0);
 float full=glassRead(p+1);size*=min(1.,max(1.,edge*2.-12.)/max(1.,full*size/44.));
 float width=full*size/44.;int align=int(lane(i,6,2));
 float x=align==0?-edge+6.:align==1?-width*.5:edge-width-6.;
 float alpha=0.,sel=0.,care=0.,under=0.;
 if(uv.x<x-5.||uv.x>x+width+6.)return vec4(0);
 for(int z=0;z<min(96,int(s[p]));z++){
  int q=p+40+z*3;vec2 placement=vec2(glassRead(q+1),glassRead(q+2))*size/44.;
  uint g=s[q];int glyphIndex=int(g&511u);
  if(glyphIndex!=0)alpha=max(alpha,glyph(glyphIndex,uv-vec2(x,y)-placement,size));
  if((g&512u)!=0u){
   float advance=float(g>>10)*size/(44.*16.);
   float from=uv.x-x-placement.x;
   alpha=max(alpha,float(from>=0.&&from<advance&&abs(uv.y-y-size*.11)<.70));
  }
 }
 if(s[p+2]!=0u&&(s[407]==uint(i+1)||(s[p+6]&1u)!=0u)){
  float q=(uv.x-x)*44./size;
  for(int j=0;j<min(10,int(s[p+4]));j++){
   float l=glassRead(p+8+2*j),r=glassRead(p+9+2*j);
   sel=max(sel,float(q>=l&&q<=r&&uv.y>y-size*.92&&uv.y<y+size*.24));
  }
  care=float((s[p+6]&2u)==0u&&abs(q-glassRead(p+3))*size/44.<.85&&uv.y>y-size*.9&&uv.y<y+size*.23);
  for(int j=0;j<min(6,int(s[p+5]));j++){
   float l=glassRead(p+28+2*j),r=glassRead(p+29+2*j);
   under=max(under,float(q>=l&&q<=r&&abs(uv.y-y-size*.19)<1.));
  }
 }
 return vec4(alpha,sel,care,under);
}
vec3 drawTensor(int i,Intersection sampleHit,vec3 c,vec3 a,vec3 b,vec4 label){
 int kind=int(lane(i,2,0));
 vec2 uv=sampleHit.uv;float d=sampleHit.distance;
 float o=lane(i,2,1)*glassRead(solvedAt(i)+22);
 vec3 tint=triple(i,2,2);float tintAmount=lane(i,2,5);
 vec3 ink=kind==2?vec3(.055,.079,.15):vec3(.96,.975,1);
 if(kind==3)return mix(c,mix(ink,tint,tintAmount),label.x*o*aa(d));
 if(kind==4)ink=vec3(.95,.97,1.);
 if(kind==6)ink=vec3(1.,.96,.46);
 if(documentLine(i)){
  vec3 canvas=mix(c,a,.36*label.y*o);
  return mix(canvas,ink,max(label.x,max(label.z,label.w))*o*aa(d));
 }
 vec3 accent=mix(a,tint,tintAmount);
 float weight=glassRead(solvedAt(i)+15);
 vec3 base=glassButton(c,accent,b,uv,d,weight,kind==2,kind==2,false,false);
 if(kind==0){
  float edge=exp(-max(-d,0.)*.12);
  base=c*.71+vec3(.05,.052,.068)+accent*(.053+.12*edge+.10*gl((uv-vec2(-110,-140))/vec2(290,300)));
  base+=(aa(d)-aa(d+1.25))*mix(accent,vec3(1),.34)*.55;
 }
 if(kind==4)base=mix(vec3(.07,.09,.13),tint,tintAmount*.68);
 if(kind==5)base=mix(c,accent,(aa(d)-aa(d+1.7))*.88);
 if(kind==6)base=vec3(.014,.018,.022)+(aa(d)-aa(d+2.))*vec3(.89,.80,.24);
 base=mix(base,tint,tintAmount*.43*float(kind<4));
 if(kind==7)base=tint;
 // The optical pass supplies c for clear glass. No default fill or blur.
 if(kind==8)base=mix(c,tint,tintAmount);
 int fieldId=int(lane(i,2,6));
 float fieldMix=lane(i,2,7);
 int colorData=58880+(fieldId-1)*72;
 if(fieldId>0&&fieldId<=32)
  base=mix(base,sampleField(colorData,i,uv),fieldMix);
 base=mix(base,a,.45*label.y);
 if(kind==7||kind==8||(fieldId>0&&fieldId<=32&&s[colorData+6]!=0u)){
  float light=fieldLuminance(clamp(mix(c,base,o*aa(d)),0.,1.));
  ink=light>=.1791288?vec3(0):vec3(1);
 }
 if(s[FOCUS]==uint(i+1)||s[406]==uint(i+1)||s[407]==uint(i+1))
  base=mix(base,vec3(.91,.97,1),(aa(d)-aa(d+2.8))*.85);
 base=mix(base,ink,max(label.x,max(label.z,label.w)));
 return mix(c,base,aa(d)*o);
}

// A bounded second scene query at a displaced point. Only surfaces behind
// this pane are eligible, so a foreground label never leaks into its lens.
// Other clear panes contribute flat captions/tint, without recursive optics.
vec3 sceneThrough(int glass,vec2 px,int view,vec3 a,vec3 b,vec3 root){
 vec2 p=lensPoint(px,view);
 vec3 c=backdrop(p,root,a,b,glassRead(CLOCK));
 c*=1.-.25*smoothstep(.13,.84,length((p-design*.5)/design));
 Ray world=rayAtPixel(px,view),hud=rayAtPixel(px,2);
 bool pinned=isPinned(glass);
 Intersection lens=surfaceAt(glass,pinned?hud:world);
 if(lens.depth==MISS)return c;
 float cap=lens.depth+(pinned?4000.:0.);
 int nearId=-1,farId=-1;
 Intersection front=Intersection(MISS,vec2(0),0),back=front;
 vec4 ink=vec4(0),under=vec4(0);
 for(int j=0;j<countTensors();++j){
  if(j==glass||lane(j,2,1)<=.005)continue;
  Intersection h=visibleSurface(j,px,view,world,hud);
  if(h.depth==MISS||h.distance>1.||!precedes(cap,glass,h.depth,j))continue;
  vec4 glyphs=caption(j,h.uv);
  if(lane(j,2,0)==3.&&glyphs.x<.003)continue;
  if(documentLine(j)&&dot(glyphs,vec4(1))<.003)continue;
  if(precedes(h.depth,j,front.depth,nearId)){
   back=front;farId=nearId;under=ink;front=h;nearId=j;ink=glyphs;
  }else if(precedes(h.depth,j,back.depth,farId)){back=h;farId=j;under=glyphs;}
 }
 [[dont_unroll]] for(int layer=0;layer<2;layer++){
  int id=layer==0?farId:nearId;
  if(id>=0)c=drawTensor(id,layer==0?back:front,c,a,b,layer==0?under:ink);
 }
 return c;
}

float lensSdf(int i,vec2 q,vec2 size,float radius){
 return lane(i,1,3)>.5?(length(q/size)-1.)*min(size.x,size.y):rounded(q,size,radius);
}

vec3 drawLayer(int i,Intersection h,vec3 behind,vec3 a,vec3 b,vec3 root,vec4 ink,vec2 px,int lens){
 if(int(lane(i,2,0))!=8)return drawTensor(i,h,behind,a,b,ink);
 int at=solvedAt(i);
 vec2 size=vec2(glassRead(at+3),glassRead(at+4));
 float radius=glassRead(at+5);
 float bevel=clamp(min(size.x,size.y)*.53,3.,26.);
 float depth=-h.distance;
 if(depth>bevel||h.distance>1.)return drawTensor(i,h,behind,a,b,ink);
 vec2 q=h.uv;
 vec2 grad=vec2(lensSdf(i,q+vec2(.5,0),size,radius)-lensSdf(i,q-vec2(.5,0),size,radius),
                lensSdf(i,q+vec2(0,.5),size,radius)-lensSdf(i,q-vec2(0,.5),size,radius));
 vec2 localNormal=grad/max(length(grad),.001);
 int view=isPinned(i)?2:lens;
 Ray ray=rayAtPixel(px,view);
 vec3 dx=rayAtPixel(px+vec2(1,0),view).origin-ray.origin;
 vec3 dy=rayAtPixel(px+vec2(0,1),view).origin-ray.origin;
 vec3 normal=fields(at+6)*localNormal.x+fields(at+9)*localNormal.y;
 vec2 screenNormal=vec2(dot(dx,normal),dot(dy,normal));
 float len=length(screenNormal);
 if(len<.0001)return drawTensor(i,h,behind,a,b,ink);
 screenNormal/=len;
 float edge=1.-smoothstep(0.,bevel,depth);
 float pixelsPerUnit=1./max(length(dx),.001);
 vec2 shifted=px-screenNormal*min(21.,bevel*.72*pixelsPerUnit)*edge;
 vec2 mirrored=px+screenNormal*min(28.,bevel*1.16*pixelsPerUnit)*edge;
 // Optical reads stay within the originating split view for world-space glass.
 float split=pc.viewport.x*glassRead(420);
 vec2 lo=vec2(s[411]!=0u&&view==1?split+.5:.5,.5);
 vec2 hi=vec2(s[411]!=0u&&view==0?split-.5:pc.viewport.x-.5,pc.viewport.y-.5);
 shifted=clamp(shifted,lo,max(lo,hi));mirrored=clamp(mirrored,lo,max(lo,hi));
 vec3 samples[2];
 [[dont_unroll]] for(int opticalRay=0;opticalRay<2;opticalRay++)
  samples[opticalRay]=sceneThrough(i,opticalRay==0?shifted:mirrored,lens,a,b,root);
 vec3 transmission=samples[0],mirror=samples[1];
 vec2 lightUV=vec2(-.52,-.85);
 if(s[REDUCED]==0u&&all(greaterThanEqual(pc.pointer.xy,vec2(0)))&&all(lessThan(pc.pointer.xy,pc.viewport.xy))){
  vec2 pointerLight=clamp((pc.pointer.xy/pc.viewport.xy-.5)*2.,vec2(-1),vec2(1));
  vec2 moving=mix(lightUV,pointerLight,.62);
  lightUV=moving/max(length(moving),.001);
 }
 float grazing=pow(edge,3.);
 float key=pow(max(0.,dot(screenNormal,lightUV)),7.);
 float bounce=pow(max(0.,dot(screenNormal,-lightUV)),12.);
 float coverage=aa(h.distance)*lane(i,2,1)*glassRead(at+22);
 vec3 optical=mix(behind,transmission,smoothstep(0.,.56,edge));
 optical=mix(optical,mirror,grazing*(.16+.21*key));
 float rim=exp(-abs(depth-1.15)*.88)*edge;
 optical=mix(optical,vec3(1.,.982,.947),rim*(.13+.70*key+.39*bounce));
 vec3 c=mix(behind,optical,coverage);
 return drawTensor(i,h,c,a,b,ink);
}

void main(){
 vec2 px=gl_FragCoord.xy;int lens=lensAt(px);
 vec2 p=lensPoint(px,lens);
 vec3 a,b,root;glassPalette(WEIGHTS,a,b,root);
 vec3 c=backdrop(p,root,a,b,glassRead(CLOCK));
 c*=1.-.25*smoothstep(.13,.84,length((p-design*.5)/design));
 Ray ray=rayAtPixel(px,lens),hud=rayAtPixel(px,2);
 int idx=-1,prior=-1;Intersection best=Intersection(MISS,vec2(0),0),prev=best;
 vec4 ink=vec4(0),underInk=vec4(0);
 for(int i=0;i<countTensors();i++){
  if(lane(i,2,1)<=.005)continue;
  Intersection h=visibleSurface(i,px,lens,ray,hud);
  if(h.depth==MISS||h.distance>1.)continue;
  vec4 glyphs=caption(i,h.uv);
  if(lane(i,2,0)==3.&&glyphs.x<.003)continue;
  if(documentLine(i)&&dot(glyphs,vec4(1))<.003)continue;
  if(nearer(h.depth,best.depth)){
   prev=best;prior=idx;underInk=ink;best=h;idx=i;ink=glyphs;
  }else if(nearer(h.depth,prev.depth)){prev=h;prior=i;underInk=glyphs;}
 }
 bool divided=false;
 [[dont_unroll]] for(int layer=0;layer<3;layer++){
  int id=layer==0?prior:layer==1?idx:-1;
  Intersection h=layer==0?prev:best;
  if(s[411]!=0u&&!divided&&(layer==2||(id>=0&&h.depth>=2000.))){
   float divider=abs(px.x-pc.viewport.x*glassRead(420));
   c=mix(c,vec3(.60,.68,.89),.45*(1.-smoothstep(.5,1.8,divider)));
   divided=true;
  }
  if(id>=0)c=drawLayer(id,h,c,a,b,root,layer==0?underInk:ink,px,lens);
 }
 if(s[423]==0u)c=glassSwatches(c,scenePoint(px),WEIGHTS);
 result=vec4(glassDisplayColor(c),1);
}
