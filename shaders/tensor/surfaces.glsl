#include "../glass/liquid.glsl"
#include "../glass/paper.glsl"
// Stable public Material IDs (see Tensor/Scene.hpp).
const int MAT_CLEAR=8, MAT_ACRYLIC=9, MAT_PAPER=10, MAT_METAL=11,
 MAT_WOOD=12, MAT_LIQUID=13, MAT_NEON=14, MAT_HOLOGRAM=15, MAT_WOOD_LIGHT=18;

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
 }else if(kind==MAT_WOOD||kind==MAT_WOOD_LIGHT){
  // Broad cathedral figure plus fine longitudinal pores, without a fake bevel.
  bool pale=kind==MAT_WOOD_LIGHT;
  vec2 knot=q-(pale?vec2(31,-11):vec2(-37,9));
  float r=length(knot*vec2(.22,1.0));
  float arch=11.*exp(-r*.034)*cos(r*.10);
  float wave=3.1*sin(q.x*.024+q.y*.045)+1.9*sin(q.x*.057-q.y*.075);
  float phase=(q.y+wave+arch)*(.42+.23*detail);
  phase+=.49*sin(q.y*.183+q.x*.011);
  float ring=pow(.5+.5*sin(phase),3.7);
  float pores=materialNoise(q*vec2(.12,.91));
  float tone=clamp(.83-ring*.59+(.55-pores)*.26,0.,1.);
  vec3 dark=mix(pale?vec3(.63,.429,.24):vec3(.26,.107,.055),tint*.48,amount);
  vec3 light=mix(pale?vec3(.89,.72,.48):vec3(.57,.32,.16),tint*.92,amount);
  c=mix(dark,light,tone);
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
