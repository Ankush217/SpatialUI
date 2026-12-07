// A thick, curved dielectric plaque, distinct from thin Clear Glass and
// flowing Liquid. The palette describes an optical coating; the background
// is still a live scene sample. This file lives in the public stock renderer.
float glassBell(float x,float mid,float spread){
 float u=(x-mid)/spread;return exp(-u*u);
}
float glassSpot(vec2 uv,vec2 center,vec2 scale){
 vec2 v=(uv-center)/scale;return exp(-dot(v,v));
}
float lagoonCoating(vec3 tint){
 return smoothstep(.47,.81,tint.g)*(1.-clamp((tint.r-.24)*1.54,0.,1.));
}
vec3 liquidGlassPigment(vec2 uv,vec3 tint){
 float warm=clamp((tint.r-.24)*1.54,0.,1.);
 float lagoon=lagoonCoating(tint);
 vec3 color=vec3(.18,.35,.69);
 color=mix(color,vec3(.105,.78,.79),.99*glassSpot(uv,vec2(-.84,-.09),vec2(.92,1.16)));
 color=mix(color,vec3(.30,.065,.55),.90*glassSpot(uv,vec2(.70,-.78),vec2(.85,1.13)));
 color=mix(color,vec3(.15,.94,.93),.96*glassSpot(uv,vec2(.59,1.04),vec2(1.26,.76)));
 color=mix(color,vec3(1.,.63,.23),(.98-.96*lagoon)*glassSpot(uv,vec2(-.80,1.02),vec2(.92,.80)));
 color=mix(color,vec3(.11,.84,.95),lagoon*.84*glassSpot(uv,vec2(-.59,.90),vec2(1.24,.48)));
 color=mix(color,vec3(1.,.56,.35),lagoon*.98*glassSpot(uv,vec2(1.02,-.91),vec2(.69,.93)));
 color=mix(color,vec3(.73,.23,.91),lagoon*.92*glassSpot(uv,vec2(1.00,.58),vec2(.78,.91)));
 vec3 reversed=vec3(.17,.23,.62);
 reversed=mix(reversed,vec3(.47,.30,.72),.93*glassSpot(uv,vec2(-.83,-.86),vec2(1.18,.88)));
 reversed=mix(reversed,vec3(.075,.76,.78),.98*glassSpot(uv,vec2(.98,-.87),vec2(1.08,.88)));
 reversed=mix(reversed,vec3(.10,.82,.89),.93*glassSpot(uv,vec2(1.,.99),vec2(.79,.75)));
 reversed=mix(reversed,vec3(.67,.16,.67),.73*glassSpot(uv,vec2(-.05,.82),vec2(.84,.85)));
 reversed=mix(reversed,vec3(1.,.34,.17),.98*glassSpot(uv,vec2(-.98,1.),vec2(.90,.83)));
 return mix(mix(color,reversed,warm),tint,.075);
}
// Smooth, bounded two-axis coating response. The coefficients interpolate
// a small set of color swatches; there are no sampled reference-image pixels.
vec3 lagoonColorBalance(vec2 q){
 vec2 u=clamp(q,vec2(-.79,-.73),vec2(.84,.77));
 float x=u.x,y=u.y,xx=x*x,yy=y*y;
 return vec3(.111,.010,.010)+x*vec3(-.068,-.120,.019)+y*vec3(-.219,-.269,-.084)
      +x*y*vec3(.066,.032,.025)+xx*vec3(.029,-.038,-.154)+yy*vec3(-.081,-.037,-.059)
      +xx*y*vec3(.215,.335,.156)+x*yy*vec3(-.104,-.042,.152)
      +xx*x*vec3(.164,.333,-.015)+yy*y*vec3(.418,.361,.205);
}
vec3 spectralColorBalance(vec2 q,float warm){
 vec2 u=clamp(q,vec2(-.84,-.81),vec2(.84,.81));
 float x=u.x,y=u.y,xx=x*x,yy=y*y;
 vec3 cool=vec3(.033,.038,-.010)+x*vec3(-.276,.082,.024)+y*vec3(.059,-.042,-.040)
   +x*y*vec3(.095,.002,-.022)+xx*vec3(.274,-.100,.061)+yy*vec3(-.099,-.007,-.070)
   +xx*y*vec3(-.109,-.044,-.040)+x*yy*vec3(.223,-.229,-.144)
   +xx*x*vec3(.311,.112,.146)+yy*y*vec3(.060,.149,.212);
 vec3 rose=vec3(-.075,.026,.069)+x*vec3(-.204,.086,.030)+y*vec3(-.109,-.206,-.054)
   +x*y*vec3(-.073,.003,.182)+xx*vec3(.149,.079,-.117)+yy*vec3(.082,-.063,-.060)
   +xx*y*vec3(-.063,.055,.022)+x*yy*vec3(.249,-.294,-.009)
   +xx*x*vec3(.249,.042,.079)+yy*y*vec3(.247,.310,.243);
 return mix(cool,rose,warm);
}
vec2 liquidGlassGradient(int i,vec2 q,vec2 size,float radius){
 float shape=lane(i,1,3);
 if(shape>.5&&shape<1.5)return normalize(q/max(size*size,vec2(1.))+vec2(.00001));
 if(shape>=1.5){
  vec2 g=vec2(lensSdf(i,q+vec2(.5,0),size,radius)-lensSdf(i,q-vec2(.5,0),size,radius),
              lensSdf(i,q+vec2(0,.5),size,radius)-lensSdf(i,q-vec2(0,.5),size,radius));
  return g/max(.001,length(g));
 }
 vec2 e=abs(q)-size+radius;
 vec2 b=max(e,vec2(0.));
 if(length(b)>.0001)return normalize(b)*sign(q);
 return (e.x>e.y?vec2(1,0):vec2(0,1))*sign(q+vec2(.0001));
}
vec3 liquidGlassColor(int i,Intersection h,vec3 behind,vec3 a,vec3 b,vec3 root,vec2 px,int lens){
 int at=solvedAt(i),view=isPinned(i)?2:lens;
 vec2 size=max(vec2(.5),vec2(glassRead(at+3),glassRead(at+4)));
 vec2 uv=h.uv/size;
 vec3 tint=triple(i,2,2);
 float amount=lane(i,2,5),detail=lane(i,7,7);
 float depth=max(-h.distance,0.);
 float bevel=clamp(min(size.x,size.y)*mix(.17,.29,detail),4.,25.);
 vec2 outer=liquidGlassGradient(i,h.uv,size,glassRead(at+5));
 vec2 key=normalize(vec2(-.54,-.84));
 vec2 light=key;
 if(s[REDUCED]==0u){
  float hover=glassRead(at+15);
  light=normalize(mix(key,materialLight(),hover*.55));
 }
 float face=dot(outer,light);
 float slope=1.-smoothstep(0.,bevel,depth);
 Ray ray=rayAtPixel(px,view);
 mat3 axes=tensorAxes(at);
 vec3 dome=normalize(axes*vec3(outer*(slope*.95)+uv*.115,sqrt(max(1.-slope*slope,.002))+.19));
 float cosView=abs(dot(ray.towardViewer,dome));
 float fresnel=.039+.79*pow(1.-clamp(cosView,0.,1.),3.8);
 vec3 see=behind;
 if(depth<bevel+1.){
  // Trace into the live scene below the face. Channel separation varies
  // with incidence; the broad transparent face isn't blurred to a fill.
  vec3 dx=rayAtPixel(px+vec2(1,0),view).origin-ray.origin;
  vec3 dy=rayAtPixel(px+vec2(0,1),view).origin-ray.origin;
  vec3 lateral=axes*vec3(outer,0.);
  vec2 stepPx=vec2(dot(dx,lateral)/max(dot(dx,dx),.0001),
                   dot(dy,lateral)/max(dot(dy,dy),.0001));
  vec2 bend=stepPx*bevel*(.72+.24*detail)*slope;
  vec2 disp=stepPx*bevel*(.08+.12*amount)*slope*slope;
  float split=pc.viewport.x*glassRead(420);
  vec2 lo=vec2(s[411]!=0u&&lens==1?split+.5:.5,.5);
  vec2 hi=vec2(s[411]!=0u&&lens==0?split-.5:pc.viewport.x-.5,pc.viewport.y-.5);
  vec2 shifted=px-bend;
  vec3 channelSeparated=vec3(0);
  [[dont_unroll]] for(int channel=0;channel<3;++channel){
   vec2 tap=clamp(shifted+float(channel-1)*disp,lo,max(lo,hi));
   channelSeparated[channel]=sceneThrough(i,tap,lens,a,b,root)[channel];
  }
  see=mix(behind,channelSeparated,.66*slope);
 }
 float upper=1.-smoothstep(-.7,.9,uv.y);
 float under=smoothstep(.33,1.04,uv.y);
 vec3 neutral=vec3(.665,.705,.754)+vec3(.080)*upper+vec3(.036)*gl(uv*vec2(.8,1.35));
 float prism=smoothstep(.34,.86,amount);
 vec3 pigment=mix(tint,liquidGlassPigment(uv,tint),prism);
 // A clear plaque retains its backdrop; thicker tinted variants retain its
 // spatial variation while absorbing neutral color along the edge.
 vec3 body=mix(see,neutral,.49);
 float lowCoat=.75*sqrt(amount)*(1.-smoothstep(.35,.86,amount));
 body=mix(body,tint,lowCoat);
 float spectral=clamp(amount*(.83+.13*detail),0.,.96);
 body=mix(body,pigment,spectral);
 float topSide=max(0.,-outer.y);
 float lowerSide=max(0.,outer.y);
 float flank=abs(outer.x);
 float wellWeight=.34+.58*topSide+.27*flank;
 body*=1.-(.18+.17*amount)*glassBell(depth,bevel*.68,bevel*.32)*wellWeight;
 body+=vec3(.042,.047,.052)*under;
 vec3 reflectColor=mix(vec3(.70,.79,.88),pigment*.7+vec3(.50),amount);
 body=mix(body,reflectColor,.67*fresnel);
 // Each bevel carries a deep inner stripe, then a thin hard outer highlight.
 // Edge breaks mimic sky / dark room / key light in a molded glossy rim.
 float seam=glassBell(depth,4.9,2.30);
 float cornerSweep=abs(outer.x*outer.y)*2.;
 float edgeWindows=.28*flank*glassBell(uv.y,-.30,.38)+.56*flank*glassBell(uv.y,.68,.24);
 float topLight=topSide*(.17+.80*glassBell(uv.x,-.49,.55)+.35*glassBell(uv.x,.69,.17));
 float bottomLight=lowerSide*(.45+.52*glassBell(uv.x,.32,.64)+.28*glassBell(uv.x,-.79,.15));
 float rim=clamp(.14+.60*topLight+.73*bottomLight+.51*cornerSweep+edgeWindows,0.,1.)*mix(.56,1.,max(detail,prism));
 float darkWindows=glassBell(face,.20,.18)*.64+glassBell(face,-.31,.15)*.33;
 darkWindows+=.36*flank*glassBell(uv.y,.04,.25)+.33*topSide*glassBell(uv.x,.75,.23);
 body=mix(body,vec3(.055,.095,.13)+pigment*.20,seam*clamp(.17+darkWindows,.0,.81));
 float bright=glassBell(depth,2.3,1.52)+.23*glassBell(depth,5.0,2.55)*bottomLight;
 vec3 whiteRim=mix(vec3(.96,.985,1.),.68+pigment*.68,.66*amount);
 body=mix(body,whiteRim,min(.95,bright*rim));
 body+=glassBell(depth,4.5,2.8)*amount*bottomLight*pigment*.51;
 body+=glassBell(depth,1.5,1.4)*vec3(.15,.16,.17)*cornerSweep;
 // Dielectric sidewall: a narrow return and a broad secondary softbox
 // reflection. Rotate the position of the return subtly with pointer light.
 float shift=(light.x-key.x)*.25;
 float right=max(outer.x,0.);
 float left=max(-outer.x,0.);
 float polished=prism*mix(.58,1.,detail);
 float lagoon=lagoonCoating(tint)*polished;
 float returnMask=lowerSide*glassBell(uv.x,-.20+shift,.68)*(1.-smoothstep(.53,.92,uv.x))
                 +right*(.88*glassBell(uv.y,-.70+shift,.17)+.68*glassBell(uv.y,.28,.16))
                 +left*lowerSide*glassBell(uv.x,-.88,.26);
 // A dark return beside the glint reads as curved transparent glass rather
 // than a uniformly drawn neon stroke.
 float hardCorner=right*topSide*2.55*glassBell(uv.x,.86,.13);
 float blackBack=glassBell(depth,2.3,1.18)*clamp(returnMask+hardCorner,0.,1.)*.96;
 body=mix(body,vec3(.047,.068,.11)+.11*pigment,blackBack*polished);
 float lowerCorner=right*lowerSide*2.25;
 float topCorner=(right+left)*topSide*1.85;
 float slash=right*(.74*glassBell(uv.y,-.44+shift,.13)+.94*glassBell(uv.y,.60+shift,.14));
 float glint=clamp(lowerCorner*.98+topCorner*.51*(1.-.74*clamp(hardCorner,0.,1.))+slash+
      .40*lowerSide*glassBell(uv.x,.65+shift,.22),0.,1.);
 vec3 reflectedLight=mix(vec3(.83,1.,1.),vec3(1.,.87,.72),
               right*glassBell(uv.y,-.39,.77)*lagoon);
 body=mix(body,reflectedLight,glassBell(depth,1.27,.72)*glint*polished);
 body+=glassBell(depth,3.83,1.15)*glint*polished*reflectedLight*.50;
 body+=glassBell(depth,2.60,.76)*lowerCorner*polished*vec3(.48,.45,.52);
 float pearl=glassBell(depth,7.1,3.8)*right*glassBell(uv.y,-.21+shift,.62);
 body+=pearl*lagoon*vec3(.33,.20,.13);
 // Strong cyan band below the face and a warm source reflected on the side.
 body+=glassBell(depth,7.5,4.8)*lowerSide*glassBell(uv.x,-.18,.86)*lagoon*vec3(.02,.11,.15);
 body+=glassSpot(uv,vec2(.81,-.46),vec2(.28,.82))*lagoon*vec3(.088,.027,.019);
 body+=glassBell(depth,8.0,5.9)*max(-face,0.)*amount*pigment*.17;
 if(polished>.005){
  vec3 balance=mix(spectralColorBalance(uv,clamp((tint.r-.24)*1.54,0.,1.)),
                   lagoonColorBalance(uv),lagoonCoating(tint));
  body+=balance*polished*smoothstep(5.,15.,depth);
 }
 // A wide key-light image appears a little inside the top face. The
 // far side of the clear bevel carries the warm softbox, then a dark
 // return before the thin outer edge.
 float upperWindow=glassBell(depth,12.7,4.35)*topSide*(.70+.30*glassBell(uv.x,-.46,.67));
 body+=upperWindow*lagoon*mix(vec3(.32,.43,.38),vec3(.37,.25,.20),smoothstep(-.15,.86,uv.x));
 float warmWall=glassBell(depth,10.0,6.4)*right*(.59+.41*glassBell(uv.y,-.45,.60));
 vec3 sideLight=mix(vec3(.29,.15,.11),vec3(.32,.16,.25),smoothstep(-.15,.85,uv.y));
 body+=warmWall*lagoon*sideLight;
 float lowerPearl=glassSpot(uv,vec2(.77,.76),vec2(.23,.16))*glassBell(depth,9.,5.2);
 body=mix(body,vec3(.99,.91,1.03),lowerPearl*lagoon*.76);
 // Keep the front of the lower lip dark, apart from faceted end glints.
 float undercut=glassBell(depth,2.95,1.55)*lowerSide*
    (1.-smoothstep(.38,.77,uv.x))*smoothstep(-.91,-.69,uv.x);
 body=mix(body,vec3(.073,.116,.177)+.18*pigment,undercut*lagoon*.89);
 // Broken reflections along the curved sidewall. The dark reflected
 // strips are bracketed by small hard glints from the ends of the key.
 // This is local to the geometric rim, with no fixed screen positions.
 float rimGloss=smoothstep(.50,.88,detail);
 float rimShift=shift*.57;
 float outerLeft=left*(.89*glassBell(uv.y,.55+rimShift,.10)+
       .78*glassBell(uv.y,-.48+rimShift,.086)+.70*topSide*glassBell(uv.x,-.88,.085));
 float outerRight=right*(.97*glassBell(uv.y,-.61+rimShift,.100)+
       .68*glassBell(uv.y,.33+rimShift,.095));
 float narrowReturn=glassBell(depth,2.15,1.27)*clamp(outerLeft+outerRight,0.,1.);
 vec3 reflectionDark=mix(vec3(.10,.13,.16),vec3(.024,.047,.074),prism);
 body=mix(body,reflectionDark+.11*pigment,narrowReturn*(.70+.24*prism)*rimGloss);
 float leftEdge=left*(glassBell(uv.y,.68+rimShift,.054)+
         .73*glassBell(uv.y,-.57+rimShift,.068));
 float rightEdge=right*(glassBell(uv.y,.68+rimShift,.096)+
        .65*glassBell(uv.y,-.46+rimShift,.072));
 float glitter=glassBell(depth,2.38,1.16)*clamp(leftEdge+rightEdge,0.,1.);
 body=mix(body,mix(vec3(.91,1.01,1.06),vec3(1.08,.98,1.04),right),
          glitter*rimGloss*(.66+.34*prism));
 // The key catches the near corner as a broad white patch, not a
 // uniform outline. A dark upper return makes the opposite corner read deep.
 float nearCorner=clamp(left*topSide*3.4,0.,1.)*glassSpot(uv,vec2(-.88,-.85),vec2(.24,.31));
 float whitePatch=glassBell(depth,4.4,4.25)*nearCorner;
 body=mix(body,vec3(.93,1.04,1.04),whitePatch*(.49+.38*prism)*rimGloss);
 float topReturn=topSide*glassBell(depth,1.65,1.15)*glassBell(uv.x,.12,.82);
 body=mix(body,pigment*.49+vec3(.09,.10,.12),topReturn*lagoon*.66);
 float farCorner=clamp(lowerSide*right*3.65,0.,1.)*glassSpot(uv,vec2(.87,.76),vec2(.22,.32));
 body=mix(body,vec3(1.08,1.03,1.10),glassBell(depth,5.65,3.1)*farCorner*polished*(.78-.33*lagoon));
 // Split the lower-right reflection into an inboard pearl and a
 // separate rim return rather than drawing one continuous white arc.
 float inboardPearl=glassSpot(uv,vec2(.804,.738),vec2(.150,.180))*glassBell(depth,12.6,5.0);
 body=mix(body,vec3(.99,.84,.98),inboardPearl*lagoon*.69);
 float insetCorner=glassSpot(uv,vec2(.686,.936),vec2(.163,.136))*glassBell(depth,4.8,2.8);
 body=mix(body,vec3(1.03,.91,1.06),insetCorner*lagoon*.83);
 float darkInterval=glassSpot(uv,vec2(.977,.532),vec2(.083,.115))*glassBell(depth,2.2,1.65);
 body=mix(body,vec3(.55,.38,.61),darkInterval*lagoon*.78);
 // A short dark return between the two bright images makes the lower
 // corner read as a polished bevel, not a single continuous white stroke.
 float cornerReturn=glassBell(outer.x,.64,.153)*glassBell(depth,3.6,2.24)*
                    clamp(lowerSide*right*2.2,0.,1.);
 body=mix(body,vec3(.49,.39,.47)+pigment*.20,cornerReturn*lagoon*.94);
 float splitCrescent=glassBell(outer.x,.59,.258)*glassBell(depth,7.9,1.88)*
                     clamp(lowerSide*right*2.,0.,1.);
 body=mix(body,body*vec3(.79,.73,.84),splitCrescent*lagoon*.80);
 float squeezeLight=glassRead(at+DROP_GLINT);
 if(squeezeLight>.001){
  // Compression increases the real bevel curvature and concentrates the
  // reflected key and floor bounce. Keep the peak for HDR output.
  float band=glassBell(uv.y+.23*uv.x,-.42,.15)*
             (.22+.78*glassSpot(uv,vec2(-.24,-.28),vec2(.70,.82)));
  float edgeFlash=glassBell(depth,3.45,2.4)*(.36+.47*max(face,0.)+.40*cornerSweep);
  float glimmer=glassSpot(uv,vec2(.56,.55),vec2(.30,.27))*.39;
  body+=squeezeLight*(vec3(.96,.94,.87)*band*.56+
         mix(vec3(.91,.98,1.),vec3(1.04,.77,.96),amount*.52)*edgeFlash*.69+
         vec3(.65,.88,1.)*glimmer);
 }
 return max(body,vec3(0.));
}

// Screen-projected soft key shadow and colored bounce, evaluated relative
// to the layer actually receiving it. Expanded tile bounds keep it local.
vec3 liquidGlassShadows(vec3 c,vec2 px,int lens,Ray world,Ray hud,int self,float from,float to){
 if(s[LIQUID_GLASS_PRESENT]==0u)return c;
 int tile=candidateTile(px);
 float occlusion=0.;
 vec3 spill=vec3(0);
 for(int word=0;word<4;word++){
  uint hits=s[tile+word];
  while(hits!=0u){
   int i=word*32+findLSB(hits);hits&=hits-1u;
   if(i==self||!hasSoftShadow(i))continue;
   Intersection h=visibleSurface(i,px,lens,world,hud);
   if(h.depth<=from+.001||h.depth>to||h.distance>64.)continue;
   int at=solvedAt(i);
   vec2 halfSize=max(vec2(.5),vec2(glassRead(at+3),glassRead(at+4)));
   float relief=clamp(7.+.255*(from<MISS*.5?24.:h.depth-from),6.,45.);
   float detail=lane(i,7,7);
   float alpha=lane(i,2,1)*glassRead(at+22);
   float chassis=smoothstep(210.,360.,halfSize.x)*smoothstep(155.,260.,halfSize.y);
   bool glass=int(lane(i,2,0))==MAT_LIQUID_GLASS;
   float chroma=lane(i,2,5);
   vec3 tint=triple(i,2,2);
   float lagoon=glass?lagoonCoating(tint)*smoothstep(.45,.96,chroma):0.;
   float softness=(4.8+relief*.15)*(1.+.58*chassis+.65*lagoon);
   vec2 shift=vec2(.47+.15*lagoon,.64+.16*lagoon)*relief*(1.+1.12*chassis);
   float projected=lensSdf(i,h.uv-shift,halfSize,glassRead(at+5));
   float contact=exp(-max(h.distance,0.)/(.45*softness+1.));
   float falloff=1.-smoothstep(-softness,softness*1.85,projected);
   float bulk=smoothstep(49.,82.,min(halfSize.x,halfSize.y));
   float shadowGain=glass?mix(mix(.84,.59,bulk),1.,chroma):mix(.96,1.13,chassis);
   occlusion=max(occlusion,((.47+.21*lagoon+.26*chassis)*falloff+.14*contact)*alpha*(.78+.22*detail)*shadowGain);
   if(glass&&chroma<.10&&bulk>.01){
    // Neutral thick glass can still focus the white key onto its mounting plate.
    vec2 uv=h.uv/halfSize;
    float pearl=glassSpot(uv,vec2(.12,1.02),vec2(.84,.14))*bulk;
    spill=max(spill,vec3(.16,.19,.23)*alpha*pearl);
   }
   float squeezeLight=glassRead(at+DROP_GLINT);
   if(glass&&squeezeLight>.001){
    vec2 uv=h.uv/halfSize;
    float rebound=glassSpot(uv,vec2(.37,1.07),vec2(.91,.24));
    float localGlow=glassBell(h.distance,4.1,7.5)*(rebound*.76+.24);
    spill=max(spill,vec3(.52,.59,.64)*localGlow*squeezeLight*alpha);
   }
   float dispersion=smoothstep(.30,.86,chroma);
   if(dispersion>.005&&glass){
    float radius=glassRead(at+5);
    float d=lensSdf(i,h.uv-vec2(6.,12.),halfSize, radius);
    vec2 uv=h.uv/halfSize;
    vec3 color=liquidGlassPigment(clamp(uv,vec2(-1.),vec2(1.)),tint);
    vec3 vivid=max(vec3(0),color-.17);
    float glow=glassBell(d,1.0,6.7+softness*.50)*(.30+.63*smoothstep(-.24,1.,uv.y+.15*uv.x));
    float pool=glassSpot(uv,vec2(-.43,1.105),vec2(.97,.128));
    float rose=glassSpot(uv,vec2(.865,1.039),vec2(.296,.275));
    float roseWing=glassSpot(uv,vec2(1.052,.64),vec2(.153,.335));
    // Separate the directional caustics instead of increasing exposure
    // globally; the center of the shadow is still darker than the plaque.
    float spillGate=(1.-smoothstep(8.,30.,max(h.distance,0.)))*
                    smoothstep(-1.01,-.81,uv.x);
    vec3 caustic=(vec3(.03,.46,.56)*pool+vec3(.70,.45,.32)*rose+
                  vec3(.46,.145,.35)*roseWing)*spillGate;
    // The peach-pink caustic sits outside the face and belongs to the receiver.
    spill=max(spill,(vivid*glow*mix(.82,.47,lagoon)+caustic*lagoon*.79)*dispersion*alpha);
   }
  }
 }
 return c*(1.-min(occlusion,.94)*vec3(1.0,.93,.84))+spill;
}
