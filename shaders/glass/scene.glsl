const int NODE_BASE=512, NODE_STRIDE=52, NODE_MAX=48;
const int HOVER=4, PRESSED=5, FOCUS=6, ACTION=7, THEME=8, REDUCED=9, MOTION=10, CLOCK=11, WEIGHTS=12, EMPHASIS=64;
const uint PANEL=1, LABEL=2, BUTTON=3;
int nodes(){return min(int(s[500]),NODE_MAX);}
int node(int i){return NODE_BASE+NODE_STRIDE*i;}
vec4 rect(int n){return vec4(glassRead(n+1),glassRead(n+2),glassRead(n+3),glassRead(n+4));}
bool enabled(int i){return i>=0&&i<nodes()&&s[node(i)]==BUTTON&&s[node(i)+11]!=0u;}
float corn(int n,vec2 halfSize){return min(glassRead(n+5),min(halfSize.x,halfSize.y));}
