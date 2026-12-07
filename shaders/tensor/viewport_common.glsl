// A viewport's image is not part of the 8x8 authoring tensor.
const int VP_MATERIAL=16,VP_STATE=13200,VP_SLOTS=13216,VP_PICK=13232,VP_DISPATCH=13240;
const int VP_SIDE=1024,VP_STRIDE=VP_SIDE*VP_SIDE;
int viewportSlot(int i){return int(lane(i,0,6))-1;}
ivec2 viewportSize(int slot){return ivec2(s[VP_STATE+slot*4],s[VP_STATE+slot*4+1]);}
vec2 viewportUV(int tensor,vec2 local){
 int at=solvedAt(tensor);
 return local / max(vec2(glassRead(at+3),glassRead(at+4))*2.,vec2(.001))+.5;
}
