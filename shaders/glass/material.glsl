const vec3 A[4]=vec3[](vec3(.36,.61,1),vec3(.26,.94,.75),vec3(1,.51,.34),vec3(.88,.70,1));
const vec3 B[4]=vec3[](vec3(.65,.44,1),vec3(.19,.57,.94),vec3(.89,.29,.56),vec3(.46,.48,.99));
const vec3 ROOT[4]=vec3[](vec3(.052,.065,.124),vec3(.035,.097,.099),vec3(.104,.054,.088),vec3(.073,.059,.125));
float aa(float d){return 1.-smoothstep(-.8,.8,d);}
float gl(vec2 v){return exp(-dot(v,v));}
vec3 backdrop(vec2 q,vec3 root,vec3 a,vec3 b,float t){
 vec3 c=root;
 c+=a*.38*gl((q-vec2(100.+45.*sin(t*.33),170.+52.*cos(t*.31)))/vec2(280,210));
 c+=b*.36*gl((q-vec2(754.+52.*cos(t*.23),530.+43.*sin(t*.43)))/vec2(323,220));
 c+=mix(a,b,.5)*.16*gl((q-vec2(570.,95.))/vec2(310,108));
 vec2 v=(q-vec2(408,390))/vec2(540,245);float ang=-.25;
 v=mat2(cos(ang),sin(ang),-sin(ang),cos(ang))*v;
 float r=length(v+vec2(0.,.07*sin(t*.28)));
 c+=mix(a,b,smoothstep(-.4,.5,v.x))*.13*exp(-abs(r-.88)*23.)*
    (.25+.75*gl(vec2((q.x-265.)/530.,(q.y-305.)/420.)));
 c+=a*.077*exp(-abs(r-1.02)*60.);
 return c;
}

void glassPalette(int base,out vec3 a,out vec3 b,out vec3 root){
 a=vec3(0);b=vec3(0);root=vec3(0);float sum=0.;
 for(int k=0;k<4;k++){float w=glassRead(base+k);a+=A[k]*w;b+=B[k]*w;root+=ROOT[k]*w;sum+=w;}
 if(sum<.001){a=A[0];b=B[0];root=ROOT[0];}
 else{a/=sum;b/=sum;root/=sum;}
}
vec3 glassButton(vec3 behind,vec3 a,vec3 b,vec2 v,float d,float h,bool op,bool primary,bool selected,bool helper){
 float top=1.-smoothstep(-25.,25.,v.y);
 vec3 base=behind*.91+vec3(.077,.080,.103)+a*(helper?.08:.035);
 if(op)base=mix(base,mix(a,b,.22)*.63+vec3(.16,.17,.24),.54+float(selected)*.33);
 if(primary)base=mix(a*.88+vec3(.09),mix(a,b,.52)*.65,1.-top);
 base+=top*(op?.135:.073);base+=mix(a,vec3(1),.36)*h*.19;
 return base+(vec3(.15)*top+a*(.065+.10*h))*(aa(d)-aa(d+1.1));
}
vec3 glassPane(vec3 behind,vec2 p,vec2 center,vec2 size,float radius,vec3 root,vec3 a,vec3 b,float t){
 vec2 q=p-center;float d=rounded(q,size,radius);
 float shadow=rounded(q-vec2(3,22),size+vec2(7,6),radius+5.);
 behind*=1.-.54*exp(-max(shadow,0.)*.042);
 if(d>=1.)return behind;
 float edge=exp(-max(-d,0.)*.087);
 vec2 bend=normalize(q+vec2(.001))*(9.+29.*edge);
 vec3 frosted=(backdrop(p+bend+vec2(-13,5),root,a,b,t)+backdrop(p+bend+vec2(14,-7),root,a,b,t)+backdrop(p+bend,root,a,b,t)*2.)*.25;
 vec3 shell=frosted*.83+vec3(.036,.042,.065)+a*.060;
 shell+=a*.095*gl((q-vec2(-size.x*.54,-size.y*.93))/vec2(205,93))+b*.066*gl((q-vec2(size.x*.80,size.y*.97))/vec2(200,118));
 shell+=edge*(.031+.045*(1.-smoothstep(80.,650.,p.y)))*a;
 float border=aa(d)-aa(d+1.55);
 vec3 rim=mix(b,a,clamp((600.-p.y)/400.,0.,1.))*.45+vec3(.24)*gl((q-vec2(-size.x*.52,-size.y))/vec2(260,145));
 return mix(behind,shell,aa(d))+rim*border;
}
vec3 glassSwatches(vec3 c,vec2 p,int weights){
 if(abs(p.y-126.)>16.||p.x<514.||p.x>620.)return c;
 for(int i=0;i<4;i++){
  float rr=length(p-glassThemeCenter(i));float weight=glassRead(weights+i);
  c=mix(c,A[i],(1.-smoothstep(4.5,6.5,rr))*(.63+.37*weight));
  c+=A[i]*weight*.12*exp(-abs(rr-8.5)*.36);
  c=mix(c,vec3(.88,.94,1),weight*(1.-smoothstep(.15,1.15,abs(rr-8.6))));
 }
 return c;
}
vec3 glassDisplayColor(vec3 c){
 c=clamp(c,0.,1.);
 if(pc.pointer.z>.5)c=mix(c/12.92,pow(max((c+.055)/1.055,vec3(0)),vec3(2.4)),step(vec3(.04045),c));
 return c;
}
