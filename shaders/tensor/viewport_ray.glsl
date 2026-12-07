layout(std430,set=0,binding=2) readonly buffer ViewportGeometry { uint g[]; };
float vf(int i){return uintBitsToFloat(g[i]);}
vec2 v2(int i){return vec2(vf(i),vf(i+1));}
vec3 v3(int i){return vec3(vf(i),vf(i+1),vf(i+2));}

#include "viewport_material.glsl"
struct VPRay {vec3 o,d;};
struct VPHit {float t;int tri;float u,v;};
vec3 vnormalize(vec3 p,vec3 fallback){float n=length(p);return n>1e-7?p/n:fallback;}
VPRay viewportRay(int head,vec2 uv,ivec2 dims){
 float yaw=vf(head+7),pitch=vf(head+8),dist=vf(head+9);
 vec3 arm=vec3(cos(pitch)*sin(yaw),sin(pitch),cos(pitch)*cos(yaw));
 // Keep the camera roll and basis defined when looking straight down or up.
 vec3 fw=-arm,right=vec3(cos(yaw),0,-sin(yaw)),up=cross(right,fw);
 vec2 ndc=(uv*2.-1.)*vec2(float(dims.x)/float(dims.y),-1.)*vf(head+10);
 return VPRay(v3(head+4)+arm*dist,normalize(fw+right*ndc.x+up*ndc.y));
}
float vpBox(int p,VPRay ray,vec3 inv,float farT){
 vec3 a=(v3(p)-ray.o)*inv,b=(v3(p+4)-ray.o)*inv;
 vec3 l=min(a,b),u=max(a,b);
 float enter=max(max(l.x,l.y),max(l.z,0.)),leave=min(min(u.x,u.y),min(u.z,farT));
 return enter<=leave?enter:1e30;
}
bool vpTriangle(int head,int at,VPRay ray,inout VPHit hit){
 vec3 p=v3(at),e1=v3(at+VP_VERTEX)-p,e2=v3(at+2*VP_VERTEX)-p,t=ray.o-p;
 vec3 a=cross(ray.d,e2);float d=dot(e1,a);
 if(abs(d)<1e-10)return false;
 float r=1./d,u=dot(t,a)*r;if(u<0.||u>1.)return false;
 vec3 b=cross(t,e1);float v=dot(ray.d,b)*r;
 if(v<0.||u+v>1.)return false;
 float depth=dot(e2,b)*r;
 if(depth<=.00005||depth>=hit.t)return false;
 int m=vpMaterial(head,at);uint flags=g[m+7];
 if((flags&4u)==0u&&d<0.)return false;
 uint mode=flags&3u;
 if(mode!=0u){
  float a=vpAlpha(head,at,m,vpBary(u,v));
  if(a<(mode==1u?vf(m+6):.004))return false;
 }
 hit=VPHit(depth,at,u,v);return true;
}
VPHit viewportTrace(int head,VPRay ray,float end,bool anyHit){
 int nodes=int(g[head+20]),tris=int(g[head+21]);
 VPHit hit=VPHit(end,-1,0,0);
 vec3 pending=vec3(ray.d.x<0.?-1.:1.,ray.d.y<0.?-1.:1.,ray.d.z<0.?-1.:1.);
 vec3 inv=pending/max(abs(ray.d),vec3(1e-12));
 if(vpBox(nodes,ray,inv,end)>end)return hit;
 int stack[32],count=1;stack[0]=0;
 while(count>0){
  int node=nodes+stack[--count]*8;
  if(vpBox(node,ray,inv,hit.t)>hit.t)continue;
  int first=int(g[node+3]);uint meta=g[node+7];
  if((meta&0x80000000u)==0u){
   for(int i=0;i<int(meta);++i)if(vpTriangle(head,tris+(first+i)*VP_TRIANGLE,ray,hit)&&anyHit)return hit;
  }else{
   int right=int(meta&0x7fffffffu);
   float a=vpBox(nodes+first*8,ray,inv,hit.t),b=vpBox(nodes+right*8,ray,inv,hit.t);
   if(a>b){int tmp=first;first=right;right=tmp;float f=a;a=b;b=f;}
   if(b<=hit.t)stack[count++]=right;
   if(a<=hit.t)stack[count++]=first;
  }
 }
 return hit;
}
float vpFloor(int head,VPRay ray){
 if((g[head+3]&1u)==0u||abs(ray.d.y)<1e-7)return 1e30;
 float t=(vf(head+11)-ray.o.y)/ray.d.y;
 return t>.00005?t:1e30;
}
