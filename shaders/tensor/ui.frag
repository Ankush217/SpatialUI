#version 460
#ifdef SPATIALUI_UI_RT
#extension GL_EXT_ray_query : require
#endif
#extension GL_EXT_control_flow_attributes : require
#define SCENE_QUAL readonly
#include "../glass/frame.glsl"
#include "tensor.glsl"
#include "viewport_common.glsl"
layout(std430,set=0,binding=3) readonly buffer ViewportPixels { uint vpPixel[]; };
#include "color_field.glsl"
#include "../glass/material.glsl"
#include "../glass/hdr.glsl"
#include "surfaces.glsl"
#include "lighting.glsl"
#include "tiles.glsl"
#include "../glass/typography.glsl"
layout(location=0) out vec4 result;
layout(std430,set=0,binding=6) readonly buffer TensorImagePixels { uint imagePixel[]; };
const int MAT_IMAGE=19;
// Bilinear filter in premultiplied alpha, so invisible pixel RGB cannot
// bleed into image edges. Color values use the compositor's display space.
vec4 imageTexel(int p){
 vec4 c=unpackUnorm4x8(imagePixel[p]);return vec4(c.rgb*c.a,c.a);
}
vec4 sampleTensorImage(int tensor,vec2 local){
 int id=int(lane(tensor,0,6));
 if(id<1||id>32||id>int(imagePixel[0]))return vec4(0);
 int head=1+3*(id-1);
 int words=imagePixel.length();
 if(head+2>=words)return vec4(0);
 ivec2 size=ivec2(imagePixel[head],imagePixel[head+1]);
 int offset=int(imagePixel[head+2]);
 if(any(lessThan(size,ivec2(1)))||any(greaterThan(size,ivec2(2048)))||
    offset<97||offset>words||size.x*size.y>words-offset)return vec4(0);
 int solved=solvedAt(tensor);
 vec2 extent=2.*vec2(glassRead(solved+3),glassRead(solved+4));
 int fit=int(lane(tensor,0,7));
 if(fit!=0){
  vec2 scale=extent/vec2(size);
  extent=vec2(size)*(fit==1?min(scale.x,scale.y):max(scale.x,scale.y));
 }
 vec2 uv=local/max(extent,vec2(.001))+.5;
 if(any(lessThan(uv,vec2(0)))||any(greaterThan(uv,vec2(1))))return vec4(0);
 vec2 pixel=clamp(uv*vec2(size)-.5,vec2(0),vec2(size-1));
 ivec2 a=ivec2(pixel),b=min(a+1,size-1);vec2 f=fract(pixel);
 return mix(mix(imageTexel(offset+a.y*size.x+a.x),imageTexel(offset+a.y*size.x+b.x),f.x),
            mix(imageTexel(offset+b.y*size.x+a.x),imageTexel(offset+b.y*size.x+b.x),f.x),f.y);
}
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
vec3 unpackViewport(uint c){return vec3(uvec3(c,c>>10,c>>20)&1023u)/1023.;}
vec3 viewportColor(int tensor,vec2 local){
 int slot=viewportSlot(tensor);
 if(slot<0||slot>=int(s[VP_SLOTS]))return vec3(.05,.08,.12);
 ivec2 size=viewportSize(slot);
 if(min(size.x,size.y)<1)return vec3(.05,.08,.12);
 vec2 xy=clamp(viewportUV(tensor,local)*vec2(size)-.5,vec2(0),vec2(max(size-1,ivec2(0))));
 ivec2 a=ivec2(floor(xy)),b=min(a+1,size-1);vec2 t=fract(xy);
 int off=slot*VP_STRIDE;
 vec3 aa=unpackViewport(vpPixel[off+a.y*VP_SIDE+a.x]);
 vec3 ab=unpackViewport(vpPixel[off+a.y*VP_SIDE+b.x]);
 vec3 ba=unpackViewport(vpPixel[off+b.y*VP_SIDE+a.x]);
 vec3 bb=unpackViewport(vpPixel[off+b.y*VP_SIDE+b.x]);
 vec3 lin=mix(mix(aa,ab,t.x),mix(ba,bb,t.x),t.y);
 return mix(lin*12.92,1.055*pow(lin,vec3(1./2.4))-.055,step(vec3(.0031308),lin));
}
vec3 drawTensor(int i,Intersection sampleHit,vec3 c,vec3 a,vec3 b,vec4 label,vec3 original,vec2 px,int lens){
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
 if(kind==MAT_CLEAR)base=mix(c,tint,tintAmount);
#ifdef SPATIALUI_LIQUID_GLASS
 if(kind==MAT_LIQUID_GLASS)
  base=lens>=0?c:mix(c,mix(vec3(.71,.76,.83),tint,.65*tintAmount),.50);
#endif
 if((kind>=MAT_ACRYLIC&&kind<=MAT_HOLOGRAM)||kind==MAT_WOOD_LIGHT)
  base=materialSurface(kind,c,uv,d,tint,tintAmount,lane(i,7,7),weight);
 if(kind==VP_MATERIAL){
  base=viewportColor(i,uv);
  base=mix(base,vec3(.68,.83,1.),(aa(d)-aa(d+1.7))*.53);
 }
 int fieldId=int(lane(i,2,6));
 float fieldMix=lane(i,2,7);
 int colorData=58880+(fieldId-1)*72;
 if(fieldId>0&&fieldId<=32)
  base=mix(base,sampleField(colorData,i,uv),fieldMix);
 if(kind==MAT_IMAGE){vec4 raster=sampleTensorImage(i,uv);base=c*(1.-raster.a)+mix(raster.rgb,tint*raster.a,tintAmount);}
 if(lens>=0&&kind!=VP_MATERIAL&&kind!=MAT_IMAGE)base=applyUILighting(i,base,sampleHit,px,lens);
 base=mix(base,a,.45*label.y);
 if(kind==7||kind>=MAT_CLEAR||(fieldId>0&&fieldId<=32&&s[colorData+6]!=0u)){
  float light=fieldLuminance(clamp(mix(original,base,o*aa(d)),0.,1.));
  ink=light>=.1791288?vec3(0):vec3(1);
 }
 if(s[FOCUS]==uint(i+1)||s[406]==uint(i+1)||s[407]==uint(i+1))
  base=mix(base,vec3(.91,.97,1),(aa(d)-aa(d+2.8))*.85);
 base=mix(base,ink,max(label.x,max(label.z,label.w)));
 return mix(original,base,aa(d)*o);
}

vec3 drawTensor(int i,Intersection sampleHit,vec3 c,vec3 a,vec3 b,vec4 label){
 return drawTensor(i,sampleHit,c,a,b,label,c,vec2(0),-1);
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
 Ray opticalRay=pinned?hud:world;
 Intersection lens=surfaceAt(glass,opticalRay);
 bool volume=lane(glass,1,3)>2.5;
 if(lens.depth==MISS&&!volume)return c;
 // An optical ray may leave the projected silhouette. Use the volume's
 // center plane as the scene-depth cutoff so foreground UI stays in front.
 float cut=volume?dot(fields(solvedAt(glass))-opticalRay.origin,opticalRay.towardViewer):lens.depth;
 float cap=cut+(pinned?4000.:0.);
 int nearId=-1,farId=-1;
 Intersection front=Intersection(MISS,vec2(0),0),back=front;
 vec4 ink=vec4(0),under=vec4(0);
 int tile=candidateTile(px);
 for(int word=0;word<4;word++){
  uint mask=s[tile+word];
  while(mask!=0u){
   int j=word*32+findLSB(mask);mask&=mask-1u;
   if(j==glass)continue;
   Intersection h=visibleSurface(j,px,view,world,hud);
   if(h.depth==MISS||h.distance>1.||!precedes(cap,glass,h.depth,j))continue;
   vec4 glyphs=caption(j,h.uv);
   if(lane(j,2,0)==3.&&glyphs.x<.003)continue;
   if(documentLine(j)&&dot(glyphs,vec4(1))<.003)continue;
   if(precedes(h.depth,j,front.depth,nearId)){
    back=front;farId=nearId;under=ink;front=h;nearId=j;ink=glyphs;
   }else if(precedes(h.depth,j,back.depth,farId)){back=h;farId=j;under=glyphs;}
  }
 }
 [[dont_unroll]] for(int layer=0;layer<2;layer++){
  int id=layer==0?farId:nearId;
  if(id>=0)c=drawTensor(id,layer==0?back:front,c,a,b,layer==0?under:ink);
 }
 return c;
}

float lensSdf(int i,vec2 q,vec2 size,float radius){
 float shape=lane(i,1,3);
 return shape>1.5?vectorDistance(i,q,size):shape>.5?(length(q/size)-1.)*min(size.x,size.y):rounded(q,size,radius);
}

#ifdef SPATIALUI_LIQUID_GLASS
#include "liquid_glass.glsl"
#endif
vec3 drawLayer(int i,Intersection h,vec3 behind,vec3 a,vec3 b,vec3 root,vec4 ink,vec2 px,int lens){
 int kind=int(lane(i,2,0));
#ifdef SPATIALUI_LIQUID_GLASS
 if(kind==MAT_LIQUID_GLASS){
  vec3 optical=liquidGlassColor(i,h,behind,a,b,root,px,lens);
  return drawTensor(i,h,optical,a,b,ink,behind,px,lens);
 }
#endif
 if(kind!=MAT_CLEAR&&kind!=MAT_ACRYLIC&&kind!=MAT_LIQUID)
  return drawTensor(i,h,behind,a,b,ink,behind,px,lens);
 int at=solvedAt(i),view=isPinned(i)?2:lens;
 vec2 size=vec2(glassRead(at+3),glassRead(at+4));
 float radius=glassRead(at+5),detail=lane(i,7,7);
 bool volume=lane(i,1,3)>2.5&&kind==MAT_CLEAR;
 float depth=-h.distance,bevel=clamp(min(size.x,size.y)*.53,3.,26.);
 vec2 q=h.uv,screenNormal=vec2(0);
 float edge=1.-smoothstep(0.,bevel,depth);
 if(h.distance>1.||(kind==MAT_CLEAR&&!volume&&depth>bevel))return drawTensor(i,h,behind,a,b,ink,behind,px,lens);
 Ray ray=rayAtPixel(px,view);
 vec3 dx=rayAtPixel(px+vec2(1,0),view).origin-ray.origin;
 vec3 dy=rayAtPixel(px+vec2(0,1),view).origin-ray.origin;
 float pixelsPerUnit=1./max(length(dx),.001);
 vec2 shifted=px,mirrored=px;
 int tapCount=1;
 vec3 orbReflection=vec3(0);
 float orbFresnel=0.,orbDepth=0.;
 if(volume){
  mat3 axes=tensorAxes(at),inv=transpose(axes);
  vec3 radii=ellipsoidRadii(at);
  float front=h.depth-(isPinned(i)?4000.:0.);
  vec3 nview=inv*ray.towardViewer;
  vec3 entry=inv*(ray.origin+ray.towardViewer*front-fields(at));
  vec3 n=normalize(entry/(radii*radii));
  const float ior=1.44;
  vec3 interior=refract(-nview,n,1./ior);
  vec3 pd=entry/radii,vd=interior/radii;
  float travel=max(0.,-2.*dot(pd,vd)/max(.00000001,dot(vd,vd)));
  vec3 exitPoint=entry+interior*travel;
  vec3 exitNormal=normalize(exitPoint/(radii*radii));
  vec3 outgoing=refract(interior,-exitNormal,ior);
  if(dot(outgoing,outgoing)<.01)outgoing=interior;
  vec3 transverse=axes*(exitPoint-entry+outgoing*min(radii.z*.42,46.));
  vec2 delta=vec2(dot(transverse,normalize(dx)),dot(transverse,normalize(dy)))*pixelsPerUnit;
  shifted+=clamp(delta,vec2(-135),vec2(135));
  orbReflection=axes*reflect(-nview,n);
  vec2 reflectionXY=vec2(dot(orbReflection,normalize(dx)),dot(orbReflection,normalize(dy)));
  mirrored+=reflectionXY*min(85.,radii.z*.76*pixelsPerUnit);
  orbFresnel=.034+.79*pow(1.-max(0.,dot(nview,n)),5.);
  orbDepth=clamp(travel/(radii.z*2.),0.,1.);
  tapCount=2;
 }else if(kind==MAT_CLEAR){
  vec2 g=vec2(lensSdf(i,q+vec2(.5,0),size,radius)-lensSdf(i,q-vec2(.5,0),size,radius),
              lensSdf(i,q+vec2(0,.5),size,radius)-lensSdf(i,q-vec2(0,.5),size,radius));
  vec2 n=g/max(length(g),.001);
  vec3 normal=fields(at+6)*n.x+fields(at+9)*n.y;
  screenNormal=vec2(dot(dx,normal),dot(dy,normal));
  float len=length(screenNormal);
  if(len<.0001)return drawTensor(i,h,behind,a,b,ink,behind,px,lens);
  screenNormal/=len;
  shifted-=screenNormal*min(21.,bevel*.72*pixelsPerUnit)*edge;
  mirrored+=screenNormal*min(28.,bevel*1.16*pixelsPerUnit)*edge;
  tapCount=2;
 }else if(kind==MAT_ACRYLIC){
  tapCount=9;
 }else{
  float t=glassRead(CLOCK),amp=(3.+9.*detail)*min(pixelsPerUnit,2.);
  shifted+=amp*liquidFlow(q,t);
 }
 float split=pc.viewport.x*glassRead(420);
 vec2 lo=vec2(s[411]!=0u&&view==1?split+.5:.5,.5);
 vec2 hi=vec2(s[411]!=0u&&view==0?split-.5:pc.viewport.x-.5,pc.viewport.y-.5);
 float blurRadius=clamp(mix(5.,23.,detail)*pixelsPerUnit,2.,42.);
 vec3 transmission=vec3(0),mirror=behind;
 [[dont_unroll]] for(int k=0;k<tapCount;k++){
  vec2 offset=kind==MAT_ACRYLIC?px+vec2(k%3-1,k/3-1)*blurRadius:(k==0?shifted:mirrored);
  vec3 sampleColor=sceneThrough(i,clamp(offset,lo,max(lo,hi)),lens,a,b,root);
  if(kind==MAT_ACRYLIC){
   float w=((k%3==1)?2.:1.)*((k/3==1)?2.:1.);
   transmission+=sampleColor*(w/16.);
  }else if(k==0)transmission=sampleColor;else mirror=sampleColor;
 }
 if(kind!=MAT_CLEAR)
  return drawTensor(i,h,transmission,a,b,ink,behind,px,lens);
 vec2 lightUV=materialLight();
 if(volume){
  vec3 softbox=normalize(vec3(lightUV*.75,.55));
  float key=pow(max(0.,dot(orbReflection,softbox)),16.);
  float streak=exp(-abs(dot(orbReflection,normalize(vec3(.23,.92,.32)))-.31)*58.)*
               smoothstep(-.46,.52,-orbReflection.x)*.42;
  float blueRim=pow(orbFresnel,.66)*smoothstep(-.4,.73,orbReflection.x);
  float thicknessGlow=smoothstep(.21,.89,orbDepth);
  vec3 through=transmission*mix(vec3(.82,.93,1.),vec3(.70,.87,1.),thicknessGlow);
  vec3 optical=mix(through,mirror,clamp(orbFresnel+.13,0.,.94));
  optical+=vec3(.62,.85,1.)*(.68*key+streak)+vec3(.12,.45,.87)*blueRim;
  optical+=vec3(.32,.11,.38)*pow(orbFresnel,.67)*smoothstep(-.2,.9,orbReflection.y);
  return drawTensor(i,h,optical,a,b,ink,behind,px,lens);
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
 return drawTensor(i,h,c,a,b,ink,c,px,lens);
}

#ifdef SPATIALUI_LIQUID_GLASS
void main(){
 vec2 px=gl_FragCoord.xy;int lens=lensAt(px);
 vec2 p=lensPoint(px,lens);
 vec3 a,b,root;glassPalette(WEIGHTS,a,b,root);
 vec3 c=backdrop(p,root,a,b,glassRead(CLOCK));
 c*=1.-.25*smoothstep(.13,.84,length((p-design*.5)/design));
 Ray ray=rayAtPixel(px,lens),hud=rayAtPixel(px,2);
 int depthBudget=s[LIQUID_GLASS_PRESENT]==0u?2:4;
 int ids[4]=int[](-1,-1,-1,-1);
 Intersection empty=Intersection(MISS,vec2(0),0);
 Intersection layers[4]=Intersection[](empty,empty,empty,empty);
 vec4 inks[4]=vec4[](vec4(0),vec4(0),vec4(0),vec4(0));
 int tile=candidateTile(px);
 for(int word=0;word<4;word++){
  uint mask=s[tile+word];
  while(mask!=0u){
   int i=word*32+findLSB(mask);mask&=mask-1u;
   Intersection h=visibleSurface(i,px,lens,ray,hud);
   if(h.depth==MISS||h.distance>1.)continue;
   vec4 glyphs=caption(i,h.uv);
   if(lane(i,2,0)==3.&&glyphs.x<.003)continue;
   if(documentLine(i)&&dot(glyphs,vec4(1))<.003)continue;
   // Inserting the hit into the depth stack also preserves stable
   // equal-depth order. Glass uses extra backing layers below captions.
   for(int k=0;k<depthBudget;++k)if(nearer(h.depth,layers[k].depth)){
    for(int j=depthBudget-1;j>k;--j){ids[j]=ids[j-1];layers[j]=layers[j-1];inks[j]=inks[j-1];}
    ids[k]=i;layers[k]=h;inks[k]=glyphs;break;
   }
  }
 }
 bool divided=false;float shadedDepth=MISS;
 [[dont_unroll]] for(int layer=depthBudget-1;layer>=-1;--layer){
  int id=layer>=0?ids[layer]:-1;
  Intersection h=layer>=0?layers[layer]:empty;
  if(s[411]!=0u&&!divided&&(layer==-1||(id>=0&&h.depth>=2000.))){
   float divider=abs(px.x-pc.viewport.x*glassRead(420));
   c=mix(c,vec3(.60,.68,.89),.45*(1.-smoothstep(.5,1.8,divider)));
   divided=true;
  }
  if(id>=0){
   c=liquidGlassShadows(c,px,lens,ray,hud,id,shadedDepth,h.depth);
   c=drawLayer(id,h,c,a,b,root,inks[layer],px,lens);
   shadedDepth=h.depth;
  }
  if(layer==-1)c=liquidGlassShadows(c,px,lens,ray,hud,ids[0],shadedDepth,1e6);
 }
 if(s[423]==0u)c=glassSwatches(c,scenePoint(px),WEIGHTS);
 result=vec4(glassOutputColor(c),1);
}
#else
void main(){
 vec2 px=gl_FragCoord.xy;int lens=lensAt(px);
 vec2 p=lensPoint(px,lens);
 vec3 a,b,root;glassPalette(WEIGHTS,a,b,root);
 vec3 c=backdrop(p,root,a,b,glassRead(CLOCK));
 c*=1.-.25*smoothstep(.13,.84,length((p-design*.5)/design));
 Ray ray=rayAtPixel(px,lens),hud=rayAtPixel(px,2);
 int idx=-1,prior=-1;Intersection best=Intersection(MISS,vec2(0),0),prev=best;
 vec4 ink=vec4(0),underInk=vec4(0);
 int tile=candidateTile(px);
 for(int word=0;word<4;word++){
  uint mask=s[tile+word];
  while(mask!=0u){
   int i=word*32+findLSB(mask);mask&=mask-1u;
   Intersection h=visibleSurface(i,px,lens,ray,hud);
   if(h.depth==MISS||h.distance>1.)continue;
   vec4 glyphs=caption(i,h.uv);
   if(lane(i,2,0)==3.&&glyphs.x<.003)continue;
   if(documentLine(i)&&dot(glyphs,vec4(1))<.003)continue;
   if(nearer(h.depth,best.depth)){
    prev=best;prior=idx;underInk=ink;best=h;idx=i;ink=glyphs;
   }else if(nearer(h.depth,prev.depth)){prev=h;prior=i;underInk=glyphs;}
  }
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
 result=vec4(glassOutputColor(c),1);
}
#endif
