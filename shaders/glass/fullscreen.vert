#version 450
void main(){
 vec2 q=vec2(float((gl_VertexIndex<<1)&2),float(gl_VertexIndex&2));
 gl_Position=vec4(q*2.-1.,0.,1.);
}
