// Tensor-world, finite geometric rays. Mesh viewports are a separate scene.
// The renderer's real solved coordinates/radii are used, not screen-space UV samples.
const int LIGHTS=13248;
const int RAY_OBJECTS=13290;
uint lightingFlags(int i){return uint(lane(i,3,7));}
bool sceneRays(){return s[LIGHTS+1]!=0u;}
bool rayObject(int i){
 return (lightingFlags(i)&1u)!=0u&&!isPinned(i)&&lane(i,2,0)!=3.&&lane(i,2,1)*glassRead(solvedAt(i)+22)>.25;
}
mat3 worldViewAxes(int view){
 int pos=view==0?403:408;
 return s[421]!=0u?mat3(1):basis(glassRead(pos),glassRead(pos+1),0.);
}
bool rayVisible(int i,vec3 hit,int view,mat3 camera){
 if(!shownAt(i,view))return false;
 int slab=view==0?412:414;
 if(hit.z<glassRead(slab)||hit.z>glassRead(slab+1))return false;
 vec2 q=(transpose(camera)*(hit-vec3(design*.5,0.))).xy*lensZoom(view)+design*.5;
 vec4 clip=vec4(lane(i,1,4),lane(i,1,5),lane(i,1,6),lane(i,1,7));
 return ((clip.x==0.&&clip.z==0.)||(q.x>=clip.x&&q.x<clip.z))
     && ((clip.y==0.&&clip.w==0.)||(q.y>=clip.y&&q.y<clip.w));
}
float rayTensor(int i,vec3 start,vec3 dir,float limit,int view,mat3 camera){
 int at=solvedAt(i);mat3 inv=transpose(tensorAxes(at));
 vec3 p=inv*(start-fields(at)),v=inv*dir;
 float shape=lane(i,1,3),t;
 if(shape>2.5){
  vec3 scale=ellipsoidRadii(at);
  vec3 o=p/scale,d=v/scale;
  float a=dot(d,d),b=dot(o,d),c=dot(o,o)-1.;
  float discriminant=b*b-a*c;
  if(discriminant<0.)return limit;
  float root=sqrt(discriminant);
  t=(-b-root)/a;
  if(t<=.35)t=(-b+root)/a;
  if(t<=.35||t>=limit)return limit;
 }else{
  if(abs(v.z)<.00001)return limit;
  t=-p.z/v.z;
  if(t<=.35||t>=limit)return limit;
  vec2 q=p.xy+v.xy*t,size=vec2(glassRead(at+3),glassRead(at+4));
  float sd=shape>1.5?vectorDistance(i,q,size):shape>.5?(length(q/size)-1.)*min(size.x,size.y):rounded(q,size,glassRead(at+5));
  if(sd>0.)return limit;
 }
 return rayVisible(i,start+t*dir,view,camera)?t:limit;
}
#ifdef SPATIALUI_UI_RT
layout(set=0,binding=5) uniform accelerationStructureEXT uiAcceleration;
#endif
int traceUI(int self,vec3 start,vec3 dir,float distance,int view,mat3 camera,bool anyHit){
#ifdef SPATIALUI_UI_RT
 if(distance<=.35)return -1;
 rayQueryEXT query;
 // Vulkan traverses the BLAS/TLAS on RT hardware. An AABB candidate
 // still gets the same exact analytic SDF, clip, and slab tests as fallback.
 uint flags=anyHit?gl_RayFlagsTerminateOnFirstHitEXT:gl_RayFlagsNoneEXT;
 rayQueryInitializeEXT(query,uiAcceleration,flags,0xff,start,.35,dir,distance);
 int nearest=-1;
 while(rayQueryProceedEXT(query)){
  if(rayQueryGetIntersectionTypeEXT(query,false)!=gl_RayQueryCandidateIntersectionAABBEXT)continue;
  int i=rayQueryGetIntersectionPrimitiveIndexEXT(query,false);
  if(i==self)continue;
  float hit=rayTensor(i,start,dir,distance,view,camera);
  if(hit<distance){
   rayQueryGenerateIntersectionEXT(query,hit);
   distance=hit;nearest=i;
  }else if(!anyHit&&nearest>=0&&i<nearest){
   // The baseline scans IDs in ascending order. Match that tie rule.
   float tied=rayTensor(i,start,dir,distance+.00001,view,camera);
   if(tied==distance)nearest=i;
  }
 }
 return nearest;
#else
 int nearest=-1;
 for(int k=0;k<4;k++){
  uint mask=s[RAY_OBJECTS+k];
  while(mask!=0u){
   int i=k*32+findLSB(mask);mask&=mask-1u;
   if(i==self)continue;
   float hit=rayTensor(i,start,dir,distance,view,camera);
   if(hit<distance){
    if(anyHit)return i;
    nearest=i;distance=hit;
   }
  }
 }
 return nearest;
#endif
}
vec3 applyUILighting(int i,vec3 base,Intersection h,vec2 pixel,int view){
 if(isPinned(i)||(lightingFlags(i)&2u)!=0u)return base;
 bool trace=sceneRays();
 bool mirror=trace&&(lightingFlags(i)&4u)!=0u;
 int lights=int(s[LIGHTS]);
 if(lights==0&&!mirror)return base;
 int at=solvedAt(i);
 Ray cameraRay=rayAtPixel(pixel,view);
 vec3 point=cameraRay.origin+h.depth*cameraRay.towardViewer;
 mat3 axes=tensorAxes(at);
 vec3 normal=axes[2];
 if(lane(i,1,3)>2.5){
  vec3 r=ellipsoidRadii(at),local=transpose(axes)*(point-fields(at));
  normal=normalize(axes*(local/(r*r)));
 }
 if(dot(normal,cameraRay.towardViewer)<0.)normal=-normal;
 vec3 shaded=base;
 mat3 camera=worldViewAxes(view);
 for(int k=0;k<lights;k++){
  int atLight=LIGHTS+4+k*8;
  vec3 radiance=fields(atLight+4);
  if(dot(radiance,vec3(1))<=0.)continue;
  vec3 toLight=fields(atLight)-point;
  float range=glassRead(atLight+3),sq=dot(toLight,toLight);
  if(sq>=range*range||sq<.01)continue;
  float d=sqrt(sq);vec3 L=toLight/d;
  float ndl=max(0.,dot(normal,L));
  if(ndl<.002)continue;
  float falloff=1.-sq/(range*range);falloff*=falloff;
  bool blocked=trace&&s[atLight+7]!=0u&&traceUI(i,point+normal*.12,L,d-.15,view,camera,true)>=0;
  vec3 halfVec=normalize(L+cameraRay.towardViewer);
  float spec=pow(max(0.,dot(normal,halfVec)),mix(50.,8.,lane(i,7,7)));
  vec3 energy=radiance*(falloff*(.33*ndl+.16*spec));
  if(!blocked)shaded+=energy*(.38+.62*base);
 }
 if(mirror){
  vec3 direction=reflect(-cameraRay.towardViewer,normal);
  int reflected=traceUI(i,point+normal*.12,direction,1800.,view,camera,false);
  if(reflected>=0){
   vec3 reflectedColor=mix(vec3(.55,.66,.83),triple(reflected,2,2),lane(reflected,2,0)==7.?1.:lane(reflected,2,5));
   float fresnel=pow(1.-clamp(dot(normal,cameraRay.towardViewer),0.,1.),3.);
   shaded=mix(shaded,reflectedColor,mix(.45,.82,fresnel)*(1.-.5*lane(i,7,7)));
  }
 }
 return shaded;
}
