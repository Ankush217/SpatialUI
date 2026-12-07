const int AUTH=512, SOLVED=8704, TEXT_ATLAS=16384, LIMIT=128, TEXT_LIMIT=128;
// Read-only result block; drag scratch occupies words 50–70.
const int PICK_DIAGNOSTICS=432;
const int MAT_LIQUID_GLASS=17, LIQUID_GLASS_PRESENT=13294;
// Resolved droplet state: travel, velocity, glint, then the un-deformed
// half-size and world center. Geometry and ray tracing see the deformed
// surface; input retains the nominal footprint through press and release.
const int DROP_TRAVEL=23,DROP_VELOCITY=24,DROP_GLINT=25,DROP_BASE_SIZE=26,DROP_BASE_CENTER=28;
const int HOVER=4, PRESSED=5, FOCUS=6, ACTION=7, ACTIONID=8, THEME=9, REDUCED=10, MOTION=11, WEIGHTS=12, CLOCK=16;
const float MISS=-1e7;
int countTensors(){return min(int(s[400]),LIMIT);}
int solvedAt(int i){return SOLVED+i*32;}
float lane(int i,int row,int col){return glassRead(AUTH+64*i+8*row+col);}
bool hasSoftShadow(int i){
 return int(lane(i,2,0))==MAT_LIQUID_GLASS||(uint(lane(i,3,7))&8u)!=0u;
}
vec3 triple(int i,int row,int col){return vec3(lane(i,row,col),lane(i,row,col+1),lane(i,row,col+2));}
vec3 fields(int p){return vec3(glassRead(p),glassRead(p+1),glassRead(p+2));}
bool interactive(int i){return i>=0&&i<countTensors()&&lane(i,3,0)>0.&&lane(i,3,1)>0.&&lane(i,2,1)>.005&&(s[422]==0u||uint(lane(i,7,0))+1u==s[422]);}
mat3 basis(float yaw,float pitch,float roll){
 float y=cos(yaw),v=sin(yaw),p=cos(pitch),q=sin(pitch),c=cos(roll),r=sin(roll);
 vec3 right=vec3(y,0,-v),down=vec3(v*q,p,y*q);return mat3(c*right+r*down,-r*right+c*down,cross(right,down));
}
struct Ray {vec3 origin;vec3 towardViewer;};
bool isPinned(int i){return lane(i,7,4)>0.;}
int lensAt(vec2 pixel){return s[411]!=0u&&pixel.x>pc.viewport.x*glassRead(420)?1:0;}
vec2 lensPoint(vec2 pixel,int view){
 if(view==2||s[411]==0u)return scenePoint(pixel);
 float left=pc.viewport.x*glassRead(420);
 vec2 size=vec2(view==0?left:pc.viewport.x-left,pc.viewport.y);
 float scale=min(size.x/design.x,size.y/design.y);
 if(view==1)pixel.x-=left;
 return (pixel-size*.5)/max(scale,.001)+design*.5;
}
float lensZoom(int view){return view==2?1.:glassRead(view==0?405:410);}
Ray rayAtPixel(vec2 px,int view){
 int pos=view==0?403:408;
 mat3 cam=view==2||s[421]!=0u?mat3(1):basis(glassRead(pos),glassRead(pos+1),0.);
 vec2 n=(lensPoint(px,view)-design*.5)/max(lensZoom(view),.01);
 return Ray(vec3(design*.5,0.)+cam[0]*n.x+cam[1]*n.y,cam[2]);
}
bool shownAt(int i,int view){
 if(view==2)return true;
 float lo=lane(i,7,5),hi=lane(i,7,6),z=lensZoom(view);
 return z>=lo&&(hi==0.||z<=hi);
}
bool slabAt(int view,Ray ray,float distance){
 if(view==2)return true;
 float z=ray.origin.z+ray.towardViewer.z*distance;
 int offset=view==0?412:414;
 return z>=glassRead(offset)&&z<=glassRead(offset+1);
}
// One GPU path resource per drawing. Shared by draw, optical samples and picking.
float vectorDistance(int i,vec2 p,vec2 size){
 float box=max(abs(p.x)-size.x,abs(p.y)-size.y);
 if(box>min(size.x,size.y)*.35+1.)return box;
 int pathId=int(lane(i,0,6));
 if(pathId<1||pathId>12)return 1e6;
 int base=61184+(pathId-1)*324;
 int count=min(int(s[base]),40);
 float u=lane(i,0,7),distance=1e6;
 bool inside=false;
 for(int j=0;j<count;++j){
  int k=base+4+j*8;
  vec2 a=mix(vec2(glassRead(k),glassRead(k+1)),vec2(glassRead(k+4),glassRead(k+5)),u)*size;
  vec2 b=mix(vec2(glassRead(k+2),glassRead(k+3)),vec2(glassRead(k+6),glassRead(k+7)),u)*size;
  vec2 d=b-a,v=p-a;
  float h=clamp(dot(v,d)/max(dot(d,d),.00001),0.,1.);
  distance=min(distance,length(v-d*h));
  if((a.y>p.y)!=(b.y>p.y)&&p.x<a.x+(p.y-a.y)*d.x/d.y)inside=!inside;
 }
 float stroke=mix(glassRead(base+2),glassRead(base+3),u)*min(size.x,size.y);
 return (s[base+1]!=0u&&inside?-distance:distance)-stroke;
}
struct Intersection {float depth;vec2 uv;float distance;};
mat3 tensorAxes(int at){
 vec3 right=fields(at+6),down=fields(at+9);
 return mat3(right,down,cross(right,down));
}
vec3 ellipsoidRadii(int at){
 return max(vec3(glassRead(at+3),glassRead(at+4),glassRead(at+5)),vec3(.5));
}
Intersection ellipsoidAt(int at,Ray ray,vec3 center,vec3 radii){
 mat3 inverseAxes=transpose(tensorAxes(at));
 vec3 o=inverseAxes*(ray.origin-center)/radii;
 vec3 v=(inverseAxes*ray.towardViewer)/radii;
 float a=dot(v,v),mid=-dot(o,v)/a;
 vec3 nearAxis=o+v*mid;
 float radial=dot(nearAxis,nearAxis);
 float edge=(sqrt(radial)-1.)*min(radii.x,radii.y);
 if(edge>1.)return Intersection(MISS,vec2(0),0);
 float front=mid+sqrt(max(1.-radial,0.)/a);
 if(abs(front)>1600.)return Intersection(MISS,vec2(0),0);
 return Intersection(front,(inverseAxes*(ray.origin+ray.towardViewer*front-center)).xy,edge);
}
Intersection surfaceAtMode(int i,Ray ray,bool inputFootprint){
 int p=solvedAt(i);
 bool nominal=inputFootprint&&abs(glassRead(p+DROP_TRAVEL))>.0001;
 vec3 center=fields(nominal?p+DROP_BASE_CENTER:p);
 vec2 size=vec2(glassRead(nominal?p+DROP_BASE_SIZE:p+3),
                glassRead(nominal?p+DROP_BASE_SIZE+1:p+4));
 float radius=nominal?lane(i,1,2)*lane(i,4,3):glassRead(p+5);
 if(lane(i,1,3)>2.5)return ellipsoidAt(p,ray,center,max(vec3(size,radius),vec3(.5)));
 vec3 right=fields(p+6),down=fields(p+9),normal=cross(right,down);
 float face=dot(normal,ray.towardViewer);
 if(abs(face)<.018)return Intersection(MISS,vec2(0),0);
 float depth=dot(center-ray.origin,normal)/face;
 if(abs(depth)>1600.)return Intersection(MISS,vec2(0),0);
 vec3 relative=ray.origin+ray.towardViewer*depth-center;
 vec2 local=vec2(dot(relative,right),dot(relative,down));
 float shape=lane(i,1,3);
 float d=shape>1.5?vectorDistance(i,local,size):
   shape>.5?(length(local/size)-1.)*min(size.x,size.y):rounded(local,size,min(radius,min(size.x,size.y)));
 return Intersection(depth,local,d);
}
Intersection surfaceAt(int i,Ray ray){return surfaceAtMode(i,ray,false);}
bool nearer(float a,float b){return a>=b-.0001;}

Intersection visibleSurfaceMode(int i,vec2 px,int lens,Ray world,Ray hud,bool inputFootprint){
 int view=isPinned(i)?2:lens;
 if(!shownAt(i,view))return Intersection(MISS,vec2(0),0);
 float left=lane(i,1,4),top=lane(i,1,5),right=lane(i,1,6),bottom=lane(i,1,7);
 bool clipX=left!=0.||right!=0.,clipY=top!=0.||bottom!=0.;
 if(clipX||clipY){
  vec2 p=lensPoint(px,view);
  if((clipX&&(p.x<left||p.x>=right))||
     (clipY&&(p.y<top||p.y>=bottom)))return Intersection(MISS,vec2(0),0);
 }
 Ray ray=view==2?hud:world;
 Intersection h=surfaceAtMode(i,ray,inputFootprint);
 if(h.depth==MISS||!slabAt(view,ray,h.depth))return Intersection(MISS,vec2(0),0);
 if(view==2)h.depth+=4000.;
 return h;
}
Intersection visibleSurface(int i,vec2 px,int lens,Ray world,Ray hud){
 return visibleSurfaceMode(i,px,lens,world,hud,false);
}
Intersection visibleInputSurface(int i,vec2 px,int lens,Ray world,Ray hud){
 return visibleSurfaceMode(i,px,lens,world,hud,true);
}
bool precedes(float a,int ai,float b,int bi){
 return a>b+.0001||(abs(a-b)<=.0001&&ai>bi);
}
