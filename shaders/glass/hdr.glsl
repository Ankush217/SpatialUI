// Final tensor output only. Existing authoring colors are sRGB-like; keep
// the SDR transfer unchanged and use extended linear sRGB for HDR radiance.
vec3 glassOutputColor(vec3 authored,vec3 hdrLight){
 if(pc.outputColor.x<.5)return glassDisplayColor(authored);
 vec3 color=max(authored,vec3(0));
 vec3 linear=mix(color/12.92,pow((color+.055)/1.055,vec3(2.4)),step(vec3(.04045),color));
 linear=max(linear+hdrLight,vec3(0));
 const mat3 toBT2020=mat3(
  .62740390,.06909729,.01639144,
  .32928304,.91954040,.08801331,
  .04331307,.01136232,.89559525);
 vec3 nits=(toBT2020*linear)*pc.outputColor.y;
 // Preserve chromaticity for highlights above the authored mastering peak.
 nits*=min(1.,pc.outputColor.z/max(max(nits.r,nits.g),max(nits.b,.001)));
 const float m1=2610./16384.,m2=2523./32.;
 const float c1=3424./4096.,c2=2413./128.,c3=2392./128.;
 vec3 v=pow(nits/10000.,vec3(m1));
 return pow((c1+c2*v)/(1.+c3*v),vec3(m2));
}
vec3 glassOutputColor(vec3 authored){return glassOutputColor(authored,vec3(0));}
