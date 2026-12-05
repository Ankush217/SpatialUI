#version 450
#define SCENE_QUAL readonly
#include "common.glsl"
#include "../glass/material.glsl"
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
void main(){
 vec2 p=scenePoint(gl_FragCoord.xy);float y=p.y;float motion=F(57);
 float t=F(59);
 vec3 a,b,root;glassPalette(60,a,b,root);
 vec3 c=backdrop(p,root,a,b,t);
 c*=1.-.24*smoothstep(.18,.8,length((p-design*.5)/design));
 float glint=fract(sin(dot(gl_FragCoord.xy,vec2(12.9898,78.233)))*43758.5453)-.5;
 c+=glint*.021;
 c=glassPane(c,p,vec2(430.,370.),vec2(202,292),35.,root,a,b,t);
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
  vec3 scr=mix(c,root*.55+vec3(.01,.018,.035),.65);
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
  bool op=col==3;bool eq=i==19;bool helper=i<3;bool selected=op&&s[2]==uint(i);
  vec2 extent=vec2(40,28)-vec2(2.6,2.0)*h*motion;
  float d=rounded(v,extent,19.);
  c*=1.-.16*exp(-max(rounded(v-vec2(0,3),extent,20.),0.)*.170);
  if(d<1.){
   c=mix(c,glassButton(c,a,b,v,d,h,op,eq,selected,helper),aa(d));
   vec3 fg=eq?vec3(.063,.079,.158):vec3(.96,.973,1);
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
