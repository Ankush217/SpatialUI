float fieldLuminance(vec3 c){
 vec3 linear=mix(c/12.92,pow(max((c+.055)/1.055,vec3(0)),vec3(2.4)),step(vec3(.04045),c));
 return dot(linear,vec3(.2126,.7152,.0722));
}
vec3 sampleField(int p,int i,vec2 uv){
 int solved=solvedAt(i);
 vec2 q=uv/max(vec2(.001),vec2(glassRead(solved+3),glassRead(solved+4)))*.5+.5;
 uint axis=s[p];
 float v=axis==0u?q.x:axis==1u?q.y:axis==2u?
    glassRead(solved+2)+uv.x*glassRead(solved+8)+uv.y*glassRead(solved+11):axis==3u?glassRead(85):0.;
 float first=glassRead(p+2);
 float t=(v+glassRead(p+4)-first)/(glassRead(p+3)-first);
 t=s[p+5]==1u?fract(t):s[p+5]==2u?1.-abs(1.-mod(t,2.)):clamp(t,0.,1.);
 vec3 c=fields(p+9);
 for(int n=1;n<min(16,int(s[p+1]));n++){
  int q=p+8+n*4;float u=glassRead(q);
  c=mix(fields(q-3),fields(q+1),clamp((t-glassRead(q-4))/(u-glassRead(q-4)),0.,1.));
  if(t<=u)break;
 }
 return c;
}
