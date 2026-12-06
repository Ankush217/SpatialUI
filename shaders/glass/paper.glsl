#ifndef SPATIALUI_PAPER_SURFACE
#define SPATIALUI_PAPER_SURFACE
float materialHash(vec2 q){return fract(sin(dot(q,vec2(127.1,311.7)))*43758.5453);}
float materialNoise(vec2 q){
 vec2 cell=floor(q),f=fract(q);f=f*f*(3.-2.*f);
 return mix(mix(materialHash(cell),materialHash(cell+vec2(1,0)),f.x),
            mix(materialHash(cell+vec2(0,1)),materialHash(cell+vec2(1,1)),f.x),f.y);
}
// A matte paper face: fine fibers and a broad, fixed diffuse gradient.
vec3 paperShade(vec2 q,float d,vec3 stock,float detail){
 float fiber=materialNoise(q*vec2(.44,.92))-.5;
 float threads=smoothstep(.67,.91,materialNoise(q*vec2(.087,.57)))-.13;
 vec3 tone=stock+vec3(.11*fiber+.065*threads)*(.55+.7*detail);
 tone+=vec3(.032)*clamp(-q.y/90.,-1.,1.);
 return tone*(1.-.088*exp(-max(-d,0.)*.17));
}
#endif
