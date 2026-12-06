#include "../glass/liquid.glsl"
#include "../glass/paper.glsl"
// Stable public Material IDs (see Tensor/Scene.hpp).
const int MAT_CLEAR=8, MAT_ACRYLIC=9, MAT_PAPER=10, MAT_METAL=11,
 MAT_WOOD=12, MAT_LIQUID=13, MAT_NEON=14, MAT_HOLOGRAM=15;

vec2 materialLight(){
 vec2 light=vec2(-.52,-.85);
 if(s[REDUCED]==0u&&all(greaterThanEqual(pc.pointer.xy,vec2(0)))&&all(lessThan(pc.pointer.xy,pc.viewport.xy))){
  vec2 cursor=clamp((pc.pointer.xy/pc.viewport.xy-.5)*2.,vec2(-1),vec2(1));
  vec2 moving=mix(light,cursor,.62);
  light=moving/max(length(moving),.001);
 }
 return light;
}
vec3 materialSurface(int kind,vec3 sampled,vec2 q,float d,vec3 tint,float amount,float detail,float hover){
 float edge=exp(-max(-d,0.)*.17);
 float rim=max(aa(d)-aa(d+1.65),0.);
 float strength=.55+.7*detail;
 float t=glassRead(CLOCK);
 vec3 c=sampled;
 if(kind==MAT_ACRYLIC){
  // sampled is the kernel average of actual layers below this plaque.
  c=mix(sampled,mix(vec3(.76,.86,.97),tint,amount),.24);
  c+=vec3((materialNoise(q*.48)-.5)*.033*strength);
  c+=vec3(.24,.31,.39)*rim;
 }else if(kind==MAT_PAPER){
  c=paperShade(q,d,mix(vec3(.92,.87,.75),tint,amount),detail);
 }else if(kind==MAT_METAL){
  vec2 light=materialLight();
  float streak=materialNoise(vec2(q.x*.044,q.y*1.45))-.5;
  float sweep=exp(-pow((q.x*.53+q.y*.85-light.x*64.)/26.,2.));
  float shade=smoothstep(-75.,75.,q.x*.34-q.y);
  c=mix(vec3(.24,.29,.33),vec3(.72,.77,.81),shade);
  c+=vec3(.39,.39,.36)*sweep+vec3(streak*.095*strength);
  c=mix(c,c*mix(vec3(.45),.53+tint*.9,amount),amount*.66);
  c=mix(c,vec3(.83,.88,.94),rim*.64);
 }else if(kind==MAT_WOOD){
  // Warped longitudinal growth rings and a small curved knot.
  float warp=materialNoise(q*vec2(.013,.043))*16.+sin(q.x*.038)*3.5;
  float knot=length((q-vec2(33,-12))*vec2(.44,1.42));
  float curve=8.*exp(-knot*.032)*sin(knot*.18);
  float fiber=.5+.5*sin((q.y+warp+curve)*(.63+.3*detail));
  float pores=materialNoise(q*vec2(.05,.89));
  vec3 dark=mix(vec3(.25,.095,.047),tint*.48,amount);
  vec3 light=mix(vec3(.69,.39,.18),tint*.92,amount);
  c=mix(dark,light,pow(fiber,.54))*(.89+.22*pores);
  c+=vec3(.085,.045,.021)*rim;
 }else if(kind==MAT_LIQUID){
  c=liquidShade(sampled,q,t,mix(vec3(.09,.53,.72),tint,amount),rim,detail);
 }else if(kind==MAT_NEON){
  vec3 glow=mix(vec3(.08,.87,1.),tint,amount);
  float pulse=.89+.11*sin(t*2.3+q.x*.025);
  c=vec3(.026,.035,.057)+glow*(.085+.17*hover+edge*.66*strength)*pulse;
  c+=mix(glow,vec3(1),.62)*rim*.81;
 }else if(kind==MAT_HOLOGRAM){
  vec2 light=materialLight();
  float hue=q.x*.012+q.y*.016+t*.7+light.x*.85;
  vec3 spectrum=.49+.43*cos(hue+vec3(0,2.094,4.188));
  float bars=.66+.34*sin(q.y*1.05-t*5.0);
  vec3 foil=mix(spectrum,tint,amount*.36);
  c=mix(sampled,vec3(.10,.10,.23)+foil*(.47+.26*bars*strength),.74);
  c+=foil*rim*.53;
 }
 return clamp(c,0.,1.);
}
