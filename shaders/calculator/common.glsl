#include "../glass/frame.glsl"
const int DISP=128, PREV=156, EXPR=184;
vec2 keyCenter(int k) { return vec2(292.+92.*float(k%4),341.+67.*float(k/4)); }
