#version 450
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
 int fieldId=int(lane(i,2,6));
 float fieldMix=lane(i,2,7);
 int colorData=58880+(fieldId-1)*72;
 if(fieldId>0&&fieldId<=32)
  base=mix(base,sampleField(colorData,i,uv),fieldMix);
 base=mix(base,a,.45*label.y);
 if(kind==7||(fieldId>0&&fieldId<=32&&s[colorData+6]!=0u)){
  float light=fieldLuminance(clamp(mix(c,base,o*aa(d)),0.,1.));
  ink=light>=.1791288?vec3(0):vec3(1);
 }
 if(s[FOCUS]==uint(i+1)||s[406]==uint(i+1)||s[407]==uint(i+1))
  base=mix(base,vec3(.91,.97,1),(aa(d)-aa(d+2.8))*.85);
 base=mix(base,ink,max(label.x,max(label.z,label.w)));
 return mix(c,base,aa(d)*o);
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
 if(prior>=0&&prev.depth<2000.)c=drawTensor(prior,prev,c,a,b,underInk);
 if(idx>=0&&best.depth<2000.)c=drawTensor(idx,best,c,a,b,ink);
 if(s[411]!=0u){
   float divider=abs(px.x-pc.viewport.x*glassRead(420));
   c=mix(c,vec3(.60,.68,.89),.45*(1.-smoothstep(.5,1.8,divider)));
 }
 if(prior>=0&&prev.depth>=2000.)c=drawTensor(prior,prev,c,a,b,underInk);
 if(idx>=0&&best.depth>=2000.)c=drawTensor(idx,best,c,a,b,ink);
 if(s[423]==0u)c=glassSwatches(c,scenePoint(px),WEIGHTS);
 result=vec4(glassDisplayColor(c),1);
}
