#ifndef SCENE_QUAL
#define SCENE_QUAL
#endif
// The calculator scene and its persistent state live in one GPU buffer.
layout(std430,set=0,binding=0) SCENE_QUAL buffer SceneState { uint s[]; };
layout(push_constant) uniform Frame { vec4 viewport; vec4 pointer; ivec4 event; vec4 outputColor; } pc;
const vec2 design=vec2(860,720);
vec2 scenePoint(vec2 px) {
 float z = min(pc.viewport.x/450.,pc.viewport.y/design.y);
 return (px-pc.viewport.xy*.5)/max(z,.001)+design*.5;
}
float rounded(vec2 q,vec2 halfSize,float r) {
 vec2 d=abs(q)-halfSize+r; return length(max(d,0.))+min(max(d.x,d.y),0.)-r;
}

float glassRead(int i){return uintBitsToFloat(s[i]);}
bool glassContains(vec2 p,vec2 center,vec2 halfSize,float radius){
 return rounded(p-center,halfSize,radius)<=0.;
}
vec2 glassThemeCenter(int i){return vec2(530.+24.*float(i),126.);}
int glassThemeHit(vec2 p){
 for(int i=0;i<4;i++)if(length(p-glassThemeCenter(i))<=10.5)return i;
 return -1;
}
