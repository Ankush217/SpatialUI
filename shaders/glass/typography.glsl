layout(std430,set=0,binding=1) readonly buffer Font { int font[]; };
float fetchGlyph(int code,ivec2 pp){
 if(pp.x<0||pp.y<0||pp.x>=64||pp.y>=64)return 0.;
 int n=pp.y*64+pp.x;
 return float((uint(font[512*8+code*1024+n/4])>>((n%4)*8))&255u)/255.;
}
float glyph(int c,vec2 q,float size){
 c=clamp(c,0,511);int m=c*8;
 vec2 uv=q*(44./size)-vec2(font[m+2],-font[m+3])-.5;
 if(uv.x< -1.||uv.y< -1.||uv.x>float(font[m])||uv.y>float(font[m+1]))return 0.;
 ivec2 ij=ivec2(floor(uv));vec2 d=fract(uv);
 return mix(mix(fetchGlyph(c,ij),fetchGlyph(c,ij+ivec2(1,0)),d.x),
            mix(fetchGlyph(c,ij+ivec2(0,1)),fetchGlyph(c,ij+ivec2(1,1)),d.x),d.y);
}
float advance(int c,float size){return float(font[clamp(c,0,511)*8+4])*size/44.;}
float shortText(vec2 p,vec2 origin,ivec4 w,int n,float size,float tracking,int align){
 if(abs(p.y-origin.y)>size||abs(p.x-origin.x)>160.)return 0.;
 float width=0.;for(int i=0;i<n;i++)width+=advance(w[i],size)+tracking;
 float pos=origin.x-(align==1?.5*width:align==2?width:0.);
 float alpha=0.;for(int i=0;i<n;i++){alpha=max(alpha,glyph(w[i],p-vec2(pos,origin.y),size));pos+=advance(w[i],size)+tracking;}
 return alpha;
}
