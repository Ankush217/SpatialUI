#version 450
#define SCENE_QUAL readonly
#include "frame.glsl"
#include "scene.glsl"
#include "material.glsl"
#include "typography.glsl"
layout(location=0) out vec4 result;
float nodeText(vec2 p,vec2 place,int n,float size,int align){
 if(abs(p.y-place.y)>size||abs(p.x-place.x)>790.)return 0.;
 int count=0;float width=0.;
 for(int z=0;z<39;z++){int c=int(s[n+12+z]);if(c==0)break;width+=advance(c,size);count++;}
 float pos=place.x-(align==1?width*.5:align==2?width:0.);
 if(p.x<pos-5.||p.x>pos+width+5.)return 0.;
 float v=0.;
 for(int z=0;z<count;z++){
  int c=int(s[n+12+z]);
  v=max(v,glyph(c,p-vec2(pos,place.y),size));pos+=advance(c,size);
  if(pos>p.x+size*.35)break;
 }
 return v;
}
void main(){
 vec2 p=scenePoint(gl_FragCoord.xy);
 vec3 a,b,root;glassPalette(WEIGHTS,a,b,root);
 float motion=glassRead(MOTION);
 float t=glassRead(CLOCK);
 vec3 c=backdrop(p,root,a,b,t);
 c*=1.-.24*smoothstep(.18,.8,length((p-design*.5)/design));
 c+=(fract(sin(dot(gl_FragCoord.xy,vec2(12.9898,78.233)))*43758.5453)-.5)*.017;
 for(int i=0;i<nodes();i++){
  int n=node(i);
  uint kind=s[n];vec4 r=rect(n);vec2 center=r.xy+r.zw*.5;vec2 v=p-center;
  vec2 size=r.zw*.5;float radius=corn(n,size);
  if(kind==PANEL){
   if(any(greaterThan(abs(v),size+vec2(125.,145.))))continue;
   c=glassPane(c,p,center,size,radius,root,a,b,t);
  }else if(kind==BUTTON){
   if(any(greaterThan(abs(v),size+vec2(21.))))continue;
   float h=glassRead(EMPHASIS+i);uint tone=s[n+6];
   vec2 inner=size-vec2(2.5,1.8)*h*motion;
   float d=rounded(v,inner,min(radius,min(inner.x,inner.y)));
   c*=1.-.19*exp(-max(rounded(v-vec2(0,3),inner,radius),0.)*.17);
   if(d<2.){
    bool usable=s[n+11]!=0u;
    vec3 surface=glassButton(c,a,b,v,d,h,tone>0u,tone==2u,false,false);
    c=mix(c,surface,aa(d)*(usable?1.:.50));
    float sz=min(glassRead(n+9),r.w*.58);
    float alpha=nodeText(p,vec2(center.x,center.y+sz*.35+motion*h),n,sz,1)*aa(d);
    vec3 fg=tone==2u?vec3(.072,.085,.16):vec3(.97,.979,1);
    c=mix(c,fg,alpha*(usable?1.:.56));
   }
   if(s[FOCUS]==uint(i+1))c=mix(c,mix(a,vec3(1),.58),.86*max(aa(d-3.)-aa(d-1.4),0.));
  }else if(kind==LABEL){
   vec3 ink=s[n+6]==1u?mix(a,vec3(.93,.96,1),.45):vec3(.966,.977,1);
   c=mix(c,ink,nodeText(p,r.xy,n,glassRead(n+9),int(s[n+10])));
  }
 }
 if(s[503]!=0)c=glassSwatches(c,p,WEIGHTS);
 result=vec4(glassDisplayColor(c),1.);
}
