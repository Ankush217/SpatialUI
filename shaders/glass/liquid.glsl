#ifndef SPATIALUI_LIQUID_SURFACE
#define SPATIALUI_LIQUID_SURFACE
// Local flow and highlights shared by Tensor Liquid and the calculator.
vec2 liquidFlow(vec2 q,float t){
 return vec2(sin(q.y*.085+t*3.2)+.4*sin(q.x*.078-t*1.8),
             cos(q.x*.081-t*2.4));
}
vec3 liquidShade(vec3 transmitted,vec2 q,float t,vec3 tint,float rim,float detail){
 float ripple=sin(q.y*.088+q.x*.053+t*3.1)*cos(q.x*.080-t*1.8);
 float crest=smoothstep(.67,.97,ripple);
 return mix(transmitted,tint,.27)+vec3(.28,.49,.59)*(crest*.23*(.55+.7*detail)+rim*.65);
}
#endif
