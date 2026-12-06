#version 450
#define SCENE_QUAL readonly
#include "common.glsl"
#include "../glass/material.glsl"
#include "../glass/liquid.glsl"
#include "../glass/paper.glsl"
#include "../glass/typography.glsl"
layout(location=0) out vec4 result;
float F(int k){return uintBitsToFloat(s[k]);}
float lineText(vec2 p,vec2 origin,int base,float size,float maxWidth){
 if(p.x>origin.x+3.||p.x<origin.x-maxWidth-3.||abs(p.y-origin.y)>size)return 0.;
 float w=0.;int n=0;
 for(int j=0;j<24;j++){int c=int(s[base+j]);if(c==0)break;w+=advance(c,size);n++;}
 size*=min(1.,maxWidth/max(1.,w));w=0.;
 for(int j=0;j<n;j++)w+=advance(int(s[base+j]),size);
 float pos=origin.x-w;float a=0.;
 for(int j=0;j<n;j++){int c=int(s[base+j]);a=max(a,glyph(c,p-vec2(pos,origin.y),size));pos+=advance(c,size);}
 return a;
}
const ivec4 lab[20]=ivec4[](
 ivec4(65,67,0,0),ivec4(130,0,0,0),ivec4(37,0,0,0),ivec4(128,0,0,0),
 ivec4(55,0,0,0),ivec4(56,0,0,0),ivec4(57,0,0,0),ivec4(129,0,0,0),
 ivec4(52,0,0,0),ivec4(53,0,0,0),ivec4(54,0,0,0),ivec4(127,0,0,0),
 ivec4(49,0,0,0),ivec4(50,0,0,0),ivec4(51,0,0,0),ivec4(43,0,0,0),
 ivec4(48,0,0,0),ivec4(48,48,0,0),ivec4(46,0,0,0),ivec4(61,0,0,0));
float word(vec2 p,vec2 start,int kind) {
 float a=0.;
 if(kind==0){
 a=max(shortText(p,start,ivec4(83,80,65,84),4,11.,1.8,0),shortText(p,start+vec2(38,0),ivec4(73,65,76,0),3,11.,1.8,0));
 }else if(kind==1){
 a=max(shortText(p,start,ivec4(67,97,108,99),4,21.,0.,0),shortText(p,start+vec2(41,0),ivec4(117,108,97,116),4,21.,0.,0));
 a=max(a,shortText(p,start+vec2(79,0),ivec4(111,114,0,0),2,21.,0.,0));
 }else if(kind==2){
 a=max(shortText(p,start,ivec4(86,85,76,75),4,10.,1.1,0),shortText(p,start+vec2(32,0),ivec4(65,78,0,0),2,10.,1.1,0));
 }else{
 if(kind==3)a=max(shortText(p,start,ivec4(65,85,82,79),4,9.,1.1,0),shortText(p,start+vec2(32,0),ivec4(82,65,0,0),2,9.,1.1,0));
 if(kind==4)a=max(shortText(p,start,ivec4(84,73,68,65),4,9.,1.1,0),shortText(p,start+vec2(27,0),ivec4(76,0,0,0),1,9.,1.1,0));
 if(kind==5)a=max(shortText(p,start,ivec4(69,77,66,69),4,9.,1.1,0),shortText(p,start+vec2(28,0),ivec4(82,0,0,0),1,9.,1.1,0));
 if(kind==6)a=max(shortText(p,start,ivec4(73,82,73,83),4,9.,1.1,0),shortText(p,start+vec2(26,0),ivec4(0),0,9.,1.1,0));
 }
 return a;
}
// The calculator has a specialized renderer. Resample its live backplate
// before composing labels, rather than warping the keypad or the displayed digits.
vec3 calcBackplate(vec2 p,vec3 root,vec3 a,vec3 b,float t){
 vec3 c=backdrop(p,root,a,b,t);
 float r=(p.y-400.)+.41*(p.x-430.)+39.*sin(p.x*.012+t*.75);
 c+=a*.22*exp(-pow(r/36.,2.));
 c+=mix(a,b,.72)*.28*exp(-pow((r+88.+15.*sin(t*.8))/47.,2.));
 c+=mix(a,vec3(1),.26)*.16*exp(-abs(r-25.)*.067);
 return c;
}
vec3 calcLiquidPane(vec3 behind,vec2 p,vec3 root,vec3 a,vec3 b,float t){
 vec2 q=p-vec2(430,370),size=vec2(202,292);
 float d=rounded(q,size,35.);
 float shadow=rounded(q-vec2(0,18),size+vec2(4,5),39.);
 behind*=1.-.44*exp(-max(shadow,0.)*.050);
 if(d>=1.)return behind;
 float edge=exp(-abs(d)*.10);
 vec2 bend=liquidFlow(q*.61,t)*16.+normalize(q+vec2(.001))*edge*20.;
 vec3 sampleColor=calcBackplate(p+bend,root,a,b,t);
 float rim=max(0.,aa(d)-aa(d+1.65));
 vec3 water=liquidShade(sampleColor,q*.56,t,mix(a,b,.42)*.42,rim,.76);
 water+=rim*mix(a,b,smoothstep(-210.,210.,q.x))*.49;
 return mix(behind,water,aa(d));
}
// Sample the moving Liquid body before text is drawn. The flat center
// uses that original pixel exactly; only the bevel bends and lights it.
vec3 calcClearKey(vec3 under,vec2 p,vec2 q,vec2 extent,float distance,float h,
                  vec3 root,vec3 a,vec3 b,float t,bool selected){
 const float bevel=11.;
 float depth=-distance;
 if(depth>=bevel)return under;
 float radius=min(19.,min(extent.x,extent.y));
 vec2 grad=vec2(rounded(q+vec2(.5,0),extent,radius)-rounded(q-vec2(.5,0),extent,radius),
                rounded(q+vec2(0,.5),extent,radius)-rounded(q-vec2(0,.5),extent,radius));
 vec2 normal=grad/max(length(grad),.001);
 float curved=1.-smoothstep(0.,bevel,max(depth,0.));
 vec2 bend=p-normal*(9.+1.5*h)*curved;
 vec2 reflected=p+normal*12.*curved;
 vec3 transmission=calcLiquidPane(backdrop(bend,root,a,b,t),bend,root,a,b,t);
 vec3 reflection=calcLiquidPane(backdrop(reflected,root,a,b,t),reflected,root,a,b,t);
 vec2 light=vec2(-.58,-.82);
 if(s[8]==0u&&all(greaterThanEqual(pc.pointer.xy,vec2(0)))&&all(lessThan(pc.pointer.xy,pc.viewport.xy))){
  vec2 fromPointer=clamp((pc.pointer.xy/pc.viewport.xy-.5)*2.,vec2(-1),vec2(1));
  light=normalize(mix(light,fromPointer,.59));
 }
 float key=pow(max(dot(normal,light),0.),6.);
 float bounce=pow(max(dot(normal,-light),0.),10.);
 float fresnel=curved*curved*curved;
 vec3 surface=mix(under,transmission,smoothstep(0.,.68,curved));
 surface=mix(surface,reflection,fresnel*(.24+.23*key));
 float rim=exp(-abs(depth-1.1)*.97)*curved;
 surface=mix(surface,vec3(.90,.97,1.),rim*(.18+.72*key+.32*bounce+.18*h));
 // Distinguish a pending operator without filling in the key.
 vec3 accent=mix(a,b,.23);
 float etch=exp(-abs(depth-1.7)*1.23)*(selected?.61:.16);
 return mix(surface,mix(accent,vec3(.92,.98,1.),.32),etch);
}
void main(){
 vec2 p=scenePoint(gl_FragCoord.xy);float y=p.y;float motion=F(57);
 float t=F(59);
 vec3 a,b,root;glassPalette(60,a,b,root);
 vec3 c=backdrop(p,root,a,b,t);
 c*=1.-.24*smoothstep(.18,.8,length((p-design*.5)/design));
 float glint=fract(sin(dot(gl_FragCoord.xy,vec2(12.9898,78.233)))*43758.5453)-.5;
 c+=glint*.021;
 c=calcLiquidPane(c,p,root,a,b,t);
 float icon=rounded(p-vec2(266,124),vec2(12,12),5.);
 if(icon<2.){
  float j=aa(icon);c=mix(c,mix(a,b,smoothstep(256.,279.,p.x))*.68,j);
  float q=min(abs(p.y-124.),abs(p.x-266.));
  if(max(abs(p.y-124.),abs(p.x-266.))<5.)c=mix(c,vec3(.92,.96,1),(.9-smoothstep(0.,1.5,q))*.91);
 }
 c=mix(c,vec3(.88,.91,.99),word(p,vec2(288,117),0)*.78);
 c=mix(c,vec3(.97,.98,1),word(p,vec2(287,140),1));
 c=glassSwatches(c,p,60);
 float screen=rounded(p-vec2(430,226.5),vec2(176,73.5),24.);
 if(screen<1.){
  vec2 displayLocal=p-vec2(430,226.5);
  vec3 displayWater=calcBackplate(p+9.*liquidFlow(displayLocal*.61,t),root,a,b,t);
  vec3 scr=mix(displayWater,root*.48+vec3(.014,.02,.033),.80);
  scr+=a*.065*gl((p-vec2(560,188))/vec2(216,105));
  scr+=vec3(.072,.078,.092)*(aa(screen)-aa(screen+1.));
  c=mix(c,scr,aa(screen));
  float expA=lineText(p,vec2(584,205),EXPR,17.,280.);
  if(s[EXPR]==0)expA=shortText(p,vec2(585,205),ivec4(82,69,65,68),4,11.,1.5,2)+shortText(p,vec2(595,205),ivec4(89),1,11.,1.5,2);
  c=mix(c,mix(a,vec3(.88,.9,1),.46),expA*.85);
  float delta=F(56)*motion;
  float shown=(1.-delta)*lineText(p,vec2(585,268+16.*delta),DISP,62.,305.);
  if(delta>.015) shown+=delta*delta*lineText(p,vec2(585,268-19.*(1.-delta)),PREV,62.,305.);
  c=mix(c,s[5]==0?vec3(.965,.978,1):vec3(1.,.72,.67),clamp(shown,0.,1.));
  float status=length(p-vec2(276,183));c+=a*.24*exp(-status*.28);
  c=mix(c,a,aa(status-2.6)*.8);
 }
 int col=int(floor((p.x-246.)/92.)), row=int(floor((p.y-307.5)/67.));
 if(col>=0&&col<4&&row>=0&&row<5){
  int i=row*4+col;float h=F(32+i);vec2 v=p-keyCenter(i);
  bool op=col==3;bool eq=i==19;bool selected=op&&s[2]==uint(i);
  vec2 extent=vec2(40,28)-vec2(2.6,2.0)*h*motion;
  float d=rounded(v,extent,19.);
  // A small cast shadow outside the lens; never shade its clear center.
  if(d>0.)c*=1.-.13*exp(-max(rounded(v-vec2(0,3),extent,20.),0.)*.188)*smoothstep(0.,1.5,d);
  if(d<1.){
   vec3 surface=eq?paperShade(v,d,vec3(.94,.89,.78)-vec3(.037)*h,.60):
                   calcClearKey(c,p,v,extent,d,h,root,a,b,t,selected);
   c=mix(c,surface,aa(d));
   vec3 fg=dot(c,vec3(.2126,.7152,.0722))>.56?vec3(.048,.064,.11):vec3(.96,.973,1);
   float txt=shortText(p,keyCenter(i)+vec2(0,7.5+h*motion*1.2),lab[i],(i==0||i==17)?2:1,op?29.:i==0?16.:24.,0.,1);
   c=mix(c,fg,txt);
  }
 }
 float seam=rounded(p-vec2(430,638),vec2(169,.45),.4);
 if(p.y>635.&&p.y<641.) c+=vec3(.20)*aa(seam)*.42;
 if(p.y>642.&&p.y<666.){
  c=mix(c,vec3(.76,.82,.94),word(p,vec2(270,651),2)*.65);
  c=mix(c,mix(a,vec3(.88,.91,1),.46),word(p,vec2(538,651),3+int(s[1]))*.8);
  c=mix(c,a,aa(length(p-vec2(528,647.5))-2.)*.70);
 }
 result=vec4(glassDisplayColor(c),1.);
}
