// Vulkan ray queries traverse the acceleration structure, while candidate
// filtering preserves the software renderer's sidedness and alpha cutoff.
layout(set=0,binding=4) uniform accelerationStructureEXT vpAcceleration;
bool viewportOccluded(int head,VPRay ray,float end){
 rayQueryEXT query;
 rayQueryInitializeEXT(query,vpAcceleration,gl_RayFlagsTerminateOnFirstHitEXT,
  1u<<uint(head/64),ray.o,.00005,ray.d,end);
 while(rayQueryProceedEXT(query)){
  int tri=int(g[head+21])+int(rayQueryGetIntersectionPrimitiveIndexEXT(query,false))*VP_TRIANGLE;
  int mat=vpMaterial(head,tri);uint flags=g[mat+7];
  if((flags&4u)==0u&&!rayQueryGetIntersectionFrontFaceEXT(query,false))continue;
  uint mode=flags&3u;
  if(mode!=0u){
   vec2 uv=rayQueryGetIntersectionBarycentricsEXT(query,false);
   if(vpAlpha(head,tri,mat,vpBary(uv.x,uv.y))<(mode==1u?vf(mat+6):.004))continue;
  }
  rayQueryConfirmIntersectionEXT(query);
 }
 return rayQueryGetIntersectionTypeEXT(query,true)!=gl_RayQueryCommittedIntersectionNoneEXT;
}
