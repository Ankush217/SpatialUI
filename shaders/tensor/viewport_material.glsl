const int VP_VERTEX=18,VP_TRIANGLE=55,VP_PART=54,VP_MATERIAL_WORDS=208,VP_MAPS=48;
vec4 v4(int i){return vec4(v3(i),vf(i+3));}
vec3 vpSrgb(vec3 c){return mix(c/12.92,pow((c+.055)/1.055,vec3(2.4)),greaterThan(c,vec3(.04045)));}
int vpMaterial(int head,int tri){return int(g[head+22])+VP_MATERIAL_WORDS*(int(g[tri+VP_PART])-1);}
int vm(int m,int channel){return m+VP_MAPS+channel*8;}
vec3 vpBary(float u,float v){return vec3(1.-u-v,u,v);}
vec4 vpCorner4(int tri,int offset,vec3 bary){return v4(tri+offset)*bary.x+v4(tri+VP_VERTEX+offset)*bary.y+v4(tri+2*VP_VERTEX+offset)*bary.z;}
vec2 vpMapUV(int tri,int map,vec3 bary){
 int o=6+2*int(g[map+1]);
 vec2 uv=v2(tri+o)*bary.x+v2(tri+VP_VERTEX+o)*bary.y+v2(tri+2*VP_VERTEX+o)*bary.z;
 float co=cos(vf(map+6)),si=sin(vf(map+6));
 return mat2(co,si,-si,co)*(uv*v2(map+4))+v2(map+2);
}
int vpWrap(int q,int span,uint mode){
 if(mode==1u)return clamp(q,0,span-1);
 int period=mode==2u?span*2:span;
 int x=((q%period)+period)%period;
 return mode==2u&&x>=span?period-x-1:x;
}
vec4 vpTexel(int base,ivec2 dim,ivec2 q,uint flags,bool srgb){
 ivec2 wrapped=ivec2(vpWrap(q.x,dim.x,flags&3u),vpWrap(q.y,dim.y,(flags>>2)&3u));
 vec4 value=unpackUnorm4x8(g[base+wrapped.x+dim.x*wrapped.y]);
 if(srgb)value.rgb=vpSrgb(value.rgb);
 return value;
}
// Approximate pixel footprint for perspective shading. Visibility queries
// use mip zero, so tiny alpha features remain individually pickable.
float vpFootprint=0.;
vec4 vpMip(int at,int level,vec2 uv,bool srgb,bool nearest){
 int base=int(g[int(g[at])+2*level+int(srgb)]);
 ivec2 dim=max(ivec2(1),ivec2(g[at+1],g[at+2])>>level);
 uint flags=g[at+3];
 vec2 xy=uv*vec2(dim)-.5;
 if(nearest)return vpTexel(base,dim,ivec2(floor(xy+.5)),flags,srgb);
 ivec2 a=ivec2(floor(xy));vec2 q=fract(xy);
 return mix(mix(vpTexel(base,dim,a,flags,srgb),vpTexel(base,dim,a+ivec2(1,0),flags,srgb),q.x),
            mix(vpTexel(base,dim,a+ivec2(0,1),flags,srgb),vpTexel(base,dim,a+1,flags,srgb),q.x),q.y);
}
vec4 vpTexture(int head,int tri,int m,int channel,vec3 bary,bool srgb){
 int p=vm(m,channel),id=int(g[p]);if(id==0)return vec4(1);
 int at=int(g[head+23])+6*(id-1);
 vec2 uv=clamp(vpMapUV(tri,p,bary),vec2(-4096),vec2(4096));
 float footprint=0.;
 if(vpFootprint>0.){
  vec2 a=vpMapUV(tri,p,vec3(1,0,0));
  vec2 u=vpMapUV(tri,p,vec3(0,1,0))-a,v=vpMapUV(tri,p,vec3(0,0,1))-a;
  vec3 a3=v3(tri);
  vec2 dim=vec2(g[at+1],g[at+2]);
  footprint=vpFootprint*max(length(u*dim)/max(.00001,length(v3(tri+VP_VERTEX)-a3)),
                            length(v*dim)/max(.00001,length(v3(tri+2*VP_VERTEX)-a3)));
 }
 if(footprint<=1.)return vpMip(at,0,uv,srgb,(g[at+3]&16u)!=0u);
 uint f=g[at+4];bool point=f==9728u||f==9984u||f==9986u;
 if(f==9728u||f==9729u)return vpMip(at,0,uv,srgb,point);
 float lod=clamp(log2(footprint),0.,float(g[at+5]-1u));
 if(f==9984u||f==9985u)return vpMip(at,int(round(lod)),uv,srgb,point);
 return mix(vpMip(at,int(floor(lod)),uv,srgb,point),vpMip(at,int(ceil(lod)),uv,srgb,point),fract(lod));
}
float vpAlpha(int head,int tri,int m,vec3 bary){
 if((g[m+7]&3u)==0u)return 1.;
 int map=vm(m,0),id=int(g[map]);float texel=1.;
 if(id!=0){
  int at=int(g[head+23])+6*(id-1);
  texel=vpMip(at,0,clamp(vpMapUV(tri,map,bary),vec2(-4096),vec2(4096)),false,(g[at+3]&16u)!=0u).a;
 }
 return clamp(vf(m+5)*vpCorner4(tri,10,bary).a*texel,0.,1.);
}
