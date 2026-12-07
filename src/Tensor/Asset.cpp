#include <SpatialUI/Tensor/Viewport3D.hpp>
#define CGLTF_IMPLEMENTATION
#include <cgltf.h>
#include <ufbx.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <functional>
#include <limits>
#include <map>
#include <stdexcept>
#include <unordered_map>

namespace spatialui::tensor::viewport {
struct Asset::Source { std::function<std::vector<Triangle>(unsigned,double)> sample; };

namespace {
using Bytes=std::vector<unsigned char>;
namespace fs=std::filesystem;
[[noreturn]] void fail(std::string message){throw std::runtime_error("Viewport asset: "+message);}
std::string name(const char* str,const char* fallback){return str&&*str?str:fallback;}
std::string name(ufbx_string str,const char* fallback){return str.length?std::string(str.data,str.length):fallback;}
bool finite(float f){return std::isfinite(f);}
glm::vec3 v3(const float* a){return {a[0],a[1],a[2]};}
Vec3 out(glm::vec3 v){return {v.x,v.y,v.z};}
Vec3 out(ufbx_vec3 v){return {float(v.x),float(v.y),float(v.z)};}
Vec3 rgb(const float* v){return {v[0],v[1],v[2]};}
Bytes file(const fs::path& path,size_t cap){
 std::ifstream in(path,std::ios::binary|std::ios::ate);
 if(!in)fail("cannot open "+path.string());
 auto n=in.tellg();if(n<1||size_t(n)>cap)fail("file exceeds size limit: "+path.string());
 Bytes bytes(static_cast<size_t>(n));in.seekg(0);
 if(!in.read(reinterpret_cast<char*>(bytes.data()),n))fail("file truncated");
 return bytes;
}
fs::path contained(const fs::path& parent,std::string_view uri){
 if(uri.empty()||uri.find_first_of(":?#\\")!=uri.npos||
    uri.find('\0')!=uri.npos||fs::u8path(uri).is_absolute())fail("only local contained relative asset paths are allowed");
 const auto root=fs::canonical(parent),path=fs::canonical(parent/fs::u8path(uri));
 const auto rel=path.lexically_relative(root);
 if(rel.empty()||*rel.begin()=="..")fail("asset reference leaves source directory");
 return path;
}
Texture decode(const void* data,size_t bytes){
 if(!data||bytes<8||bytes>16*1024*1024)fail("image is missing or too large");
 const auto* raw=static_cast<const unsigned char*>(data);
 const char* type=raw[0]==0x89&&raw[1]=='P'&&raw[2]=='N'&&raw[3]=='G'?"png":raw[0]==0xff&&raw[1]==0xd8?"jpeg":nullptr;
 if(!type)fail("only PNG and JPEG textures are supported");
 GError* err=nullptr;
 auto unref=[](GdkPixbufLoader* p){g_object_unref(p);};
 std::unique_ptr<GdkPixbufLoader,decltype(unref)> loader(gdk_pixbuf_loader_new_with_type(type,&err),unref);
 if(err){g_error_free(err);err=nullptr;}
 if(!loader)fail("image decoder unavailable");
 bool large=false;
 g_signal_connect(loader.get(),"size-prepared",G_CALLBACK(+[](GdkPixbufLoader* l,int w,int h,void* p){
  if(w<=0||h<=0||w>1024||h>1024){*static_cast<bool*>(p)=true;gdk_pixbuf_loader_set_size(l,1,1);}
 }),&large);
 bool ok=gdk_pixbuf_loader_write(loader.get(),raw,bytes,&err);
 if(err){g_error_free(err);err=nullptr;}
 bool end=gdk_pixbuf_loader_close(loader.get(),&err);
 if(err)g_error_free(err);
 auto* image=gdk_pixbuf_loader_get_pixbuf(loader.get());
 if(!ok||!end||!image||large)fail("image decode failed or exceeds 1024x1024");
 Texture t{unsigned(gdk_pixbuf_get_width(image)),unsigned(gdk_pixbuf_get_height(image)),{}};
 auto* pixels=gdk_pixbuf_read_pixels(image);
 auto row=gdk_pixbuf_get_rowstride(image),stride=gdk_pixbuf_get_n_channels(image);
 t.rgba.reserve(t.width*t.height);
 for(unsigned y=0;y<t.height;++y)for(unsigned x=0;x<t.width;++x){
  auto p=pixels+y*size_t(row)+x*size_t(stride);
  t.rgba.push_back(unsigned(p[0])|(unsigned(p[1])<<8)|(unsigned(p[2])<<16)|((stride==4?unsigned(p[3]):255u)<<24));
 }
 return t;
}
unsigned addTexture(Model& m,Texture t){
 size_t total=t.rgba.size();
 for(const auto& v:m.textures)total+=v.rgba.size();
 if(total>maxTexturePixels||m.textures.size()>=64)fail("combined texture budget exceeded");
 m.textures.push_back(std::move(t));return unsigned(m.textures.size());
}
struct GFile {fs::path root;size_t remaining=64*1024*1024;};
cgltf_result readLocal(const cgltf_memory_options* memory,const cgltf_file_options* options,const char* p,cgltf_size* length,void** result){
 try{
  auto& files=*static_cast<GFile*>(options->user_data);
  auto requested=fs::u8path(p);
  auto relative=fs::absolute(requested).lexically_relative(files.root);
  const auto utf8=relative.generic_u8string();
  auto bytes=file(contained(files.root,{reinterpret_cast<const char*>(utf8.data()),utf8.size()}),std::min(files.remaining,size_t(32*1024*1024)));
  if(*length&&bytes.size()<*length)return cgltf_result_data_too_short;
  *length=bytes.size();files.remaining-=bytes.size();
  *result=memory->alloc_func?memory->alloc_func(memory->user_data,*length):std::malloc(*length);
  if(!*result)return cgltf_result_out_of_memory;
  std::copy(bytes.begin(),bytes.end(),static_cast<unsigned char*>(*result));return cgltf_result_success;
 }catch(...){return cgltf_result_io_error;}
}
struct Access {
 size_t count{},lanes{};
 std::vector<float> words;
 float component(size_t i,size_t j=0)const{return words.at(i*lanes+j);}
 glm::vec3 xyz(size_t i)const{return v3(words.data()+i*lanes);}
};
Access read(const cgltf_accessor* a,size_t lanes,size_t max=900000){
 if(!a||a->count>max||cgltf_num_components(a->type)!=lanes)fail("invalid accessor format or size");
 Access result{a->count,lanes,std::vector<float>(a->count*lanes)};
 if(cgltf_accessor_unpack_floats(a,result.words.data(),result.words.size())!=result.words.size()||
    !std::ranges::all_of(result.words,finite))fail("invalid accessor data");
 return result;
}
const cgltf_accessor* attr(const cgltf_primitive& p,cgltf_attribute_type t,int index=0){
 for(size_t i=0;i<p.attributes_count;++i)if(p.attributes[i].type==t&&p.attributes[i].index==index)return p.attributes[i].data;
 return nullptr;
}
struct Gltf {
 struct Morph {std::vector<glm::vec3> p,n,t;};
 struct SkinW {unsigned joint;float weight;};
 struct Primitive {
  unsigned node,part;
  std::vector<Vertex> vertices;
  std::vector<unsigned> indices;
  std::vector<std::vector<SkinW>> weights;
  std::vector<Morph> morphs;
 };
 struct Node {glm::mat4 matrix{1};glm::vec3 pos{0},scale{1};glm::quat rot{1,0,0,0};int parent=-1,skin=-1;bool matrixOnly=false;std::vector<float> morph;};
 struct Skin {std::vector<unsigned> joints;std::vector<glm::mat4> bind;};
 struct Channel {unsigned node;cgltf_animation_path_type path;cgltf_interpolation_type interpolation;std::vector<float> keys;Access values;unsigned components;};
 using ClipData=std::vector<Channel>;
 std::vector<Node> nodes;
 std::vector<Skin> skins;
 std::vector<Primitive> shapes;
 std::vector<ClipData> clips;
 std::map<const cgltf_texture*,unsigned> textures;
 unsigned texture(Model& m,const cgltf_texture* tex,const fs::path& root){
  if(!tex)return 0;if(auto f=textures.find(tex);f!=textures.end())return f->second;
  auto img=tex->image;
  if(!img)fail("texture has no PNG/JPEG source");
  Texture t;
  if(img->buffer_view){
   auto* p=cgltf_buffer_view_data(img->buffer_view);
   t=decode(p,img->buffer_view->size);
  }else if(img->uri&&std::string_view(img->uri).starts_with("data:")){
   std::string_view uri(img->uri);auto comma=uri.find(',');
   if(comma==uri.npos||!uri.substr(0,comma).ends_with(";base64")||uri.size()>22*1024*1024)fail("invalid texture data URI");
   gsize length=0;auto* p=g_base64_decode(img->uri+comma+1,&length);
   std::unique_ptr<guchar,decltype(&g_free)> bytes(p,g_free);
   t=decode(p,length);
  }else if(img->uri){
   std::string uri(img->uri);uri.resize(cgltf_decode_uri(uri.data()));
   auto bytes=file(contained(root,uri),16*1024*1024);t=decode(bytes.data(),bytes.size());
  }else fail("missing image data");
  if(auto s=tex->sampler){
   auto wrap=[](int i){return i==33071?Wrap::clamp:i==33648?Wrap::mirror:Wrap::repeat;};
   t.wrapU=wrap(s->wrap_s);t.wrapV=wrap(s->wrap_t);t.nearest=s->mag_filter==9728;t.minFilter=s->min_filter?unsigned(s->min_filter):9987u;
  }
  return textures[tex]=addTexture(m,std::move(t));
 }
 Part material(Model& m,const cgltf_material* a,const fs::path& root){
  Part p;p.color={1,1,1};p.metallic=1;p.roughness=1;p.doubleSided=false;
  if(!a)return p;
  const auto& mr=a->pbr_metallic_roughness;
  auto map=[&](Map slot,const cgltf_texture_view& in){
   if(!in.texture)return;
   auto& o=p.maps[slot];o.texture=texture(m,in.texture,root);o.uvSet=unsigned(in.has_transform&&in.transform.has_texcoord?in.transform.texcoord:in.texcoord);
   if(o.uvSet>1)fail("only TEXCOORD_0 and TEXCOORD_1 are supported");
   o.strength=in.scale;
   if(in.has_transform){o.offset={in.transform.offset[0],in.transform.offset[1]};o.scale={in.transform.scale[0],in.transform.scale[1]};o.rotation=in.transform.rotation;}
  };
  if(a->has_pbr_metallic_roughness){
   p.color=rgb(mr.base_color_factor);p.alpha=mr.base_color_factor[3];p.roughness=mr.roughness_factor;p.metallic=mr.metallic_factor;
   map(baseColor,mr.base_color_texture);map(metalRough,mr.metallic_roughness_texture);
  }
  p.alphaMode=a->alpha_mode==cgltf_alpha_mode_mask?Alpha::mask:a->alpha_mode==cgltf_alpha_mode_blend?Alpha::blend:Alpha::opaque;
  p.alphaCutoff=a->alpha_cutoff;p.unlit=a->unlit;p.doubleSided=a->double_sided;
  p.emission=rgb(a->emissive_factor);
  map(normal,a->normal_texture);map(occlusion,a->occlusion_texture);map(emissive,a->emissive_texture);
  if(a->has_emissive_strength)p.emissiveStrength=a->emissive_strength.emissive_strength;
  if(a->has_ior)p.ior=a->ior.ior;
  if(a->has_specular){
   p.specularFactor=a->specular.specular_factor;p.specularColorFactor=rgb(a->specular.specular_color_factor);
   map(specular,a->specular.specular_texture);map(specularColor,a->specular.specular_color_texture);
  }
  if(a->has_clearcoat){
   p.clearcoat=a->clearcoat.clearcoat_factor;p.clearcoatRoughness=a->clearcoat.clearcoat_roughness_factor;
   map(coat,a->clearcoat.clearcoat_texture);map(coatRough,a->clearcoat.clearcoat_roughness_texture);map(coatNormal,a->clearcoat.clearcoat_normal_texture);
  }
  if(a->has_sheen){
   p.sheen=rgb(a->sheen.sheen_color_factor);p.sheenRoughness=a->sheen.sheen_roughness_factor;
   map(sheenColor,a->sheen.sheen_color_texture);map(sheenRough,a->sheen.sheen_roughness_texture);
  }
  if(a->has_transmission){p.transmission=a->transmission.transmission_factor;map(transmission,a->transmission.transmission_texture);}
  if(a->has_volume){
   p.thickness=a->volume.thickness_factor;p.attenuation=rgb(a->volume.attenuation_color);
   p.attenuationDistance=std::isfinite(a->volume.attenuation_distance)?a->volume.attenuation_distance:0;
   map(thickness,a->volume.thickness_texture);
  }
  if(a->has_iridescence){
   p.iridescence=a->iridescence.iridescence_factor;p.iridescenceIor=a->iridescence.iridescence_ior;
   p.filmMin=a->iridescence.iridescence_thickness_min;p.filmMax=a->iridescence.iridescence_thickness_max;
   map(iridescenceMap,a->iridescence.iridescence_texture);map(iridescenceThickness,a->iridescence.iridescence_thickness_texture);
  }
  if(a->has_anisotropy){
   p.anisotropy=a->anisotropy.anisotropy_strength;p.anisotropyRotation=a->anisotropy.anisotropy_rotation;
   map(anisotropyMap,a->anisotropy.anisotropy_texture);
  }
  if(a->has_diffuse_transmission){
   p.diffuseTransmission=a->diffuse_transmission.diffuse_transmission_factor;
   p.diffuseTransmissionColor=rgb(a->diffuse_transmission.diffuse_transmission_color_factor);
   map(diffuseTransmissionMap,a->diffuse_transmission.diffuse_transmission_texture);
   map(diffuseTransmissionColorMap,a->diffuse_transmission.diffuse_transmission_color_texture);
  }
  if(a->has_dispersion)p.dispersion=a->dispersion.dispersion;
  if(a->has_pbr_specular_glossiness){
   const auto& legacy=a->pbr_specular_glossiness;
   p.specGloss=true;p.color=rgb(legacy.diffuse_factor);p.alpha=legacy.diffuse_factor[3];
   p.roughness=1-legacy.glossiness_factor;p.metallic=0;p.legacySpecular=rgb(legacy.specular_factor);
   map(baseColor,legacy.diffuse_texture);map(specGlossMap,legacy.specular_glossiness_texture);
  }
  return p;
 }
 void primitive(unsigned node,const cgltf_primitive& p,Part part,Model& model){
  if(p.type!=cgltf_primitive_type_triangles&&p.type!=cgltf_primitive_type_triangle_strip&&p.type!=cgltf_primitive_type_triangle_fan)
   fail("Viewport3D does not render point or line primitives");
  if(p.has_draco_mesh_compression)fail("Draco-compressed geometry is not supported");
  auto xyz=read(attr(p,cgltf_attribute_type_position),3,maxTriangles*3);
  auto& dst=shapes.emplace_back();dst.node=node;dst.part=unsigned(model.parts.size()+1);
  model.parts.push_back(std::move(part));
  dst.vertices.resize(xyz.count);
  for(size_t j=0;j<xyz.count;++j)dst.vertices[j].position=out(xyz.xyz(j));
  auto copy=[&]<class F>(cgltf_attribute_type kind,int index,size_t lanes,F f){
   auto* source=attr(p,kind,index);if(!source)return;
   if(lanes==0)lanes=cgltf_num_components(source->type);
   auto a=read(source,lanes,xyz.count);if(a.count!=xyz.count)fail("vertex attribute size mismatch");
   for(size_t j=0;j<a.count;++j)f(dst.vertices[j],a.words.data()+j*lanes,lanes);
  };
  copy(cgltf_attribute_type_normal,0,3,[](Vertex& v,const float* f,size_t){v.normal=rgb(f);});
  copy(cgltf_attribute_type_texcoord,0,2,[](Vertex& v,const float* f,size_t){v.uv={f[0],f[1]};});
  copy(cgltf_attribute_type_texcoord,1,2,[](Vertex& v,const float* f,size_t){v.uv1={f[0],f[1]};});
  copy(cgltf_attribute_type_tangent,0,4,[](Vertex& v,const float* f,size_t){v.tangent={f[0],f[1],f[2],f[3]};});
  copy(cgltf_attribute_type_color,0,0,[](Vertex& v,const float* f,size_t n){if(n!=3&&n!=4)fail("invalid vertex color");v.color={f[0],f[1],f[2],n==4?f[3]:1};});
  if(nodes[node].skin>=0){
   dst.weights.resize(xyz.count);const auto& skin=skins.at(size_t(nodes[node].skin));
   for(int lane=0;lane<4;++lane){
    auto* joints=attr(p,cgltf_attribute_type_joints,lane);auto* weights=attr(p,cgltf_attribute_type_weights,lane);
    if(!joints&&!weights&&lane>0)break;
    auto ji=read(joints,4,xyz.count),we=read(weights,4,xyz.count);
    if(ji.count!=xyz.count||we.count!=xyz.count)fail("skinning vertex count mismatch");
    for(size_t v=0;v<xyz.count;++v)for(unsigned w=0;w<4;++w){
     float joint=ji.component(v,w),weight=we.component(v,w);
     if(joint<0||joint>=float(skin.joints.size())||std::floor(joint)!=joint||weight<0||weight>1)fail("invalid joint or skin weight");
     if(weight>0)dst.weights[v].push_back({unsigned(joint),weight});
    }
   }
  }
  if(p.targets_count>32)fail("too many morph targets");
  for(size_t i=0;i<p.targets_count;++i){
   auto& target=dst.morphs.emplace_back();
   for(size_t j=0;j<p.targets[i].attributes_count;++j){
    const auto& a=p.targets[i].attributes[j];auto* outData=a.type==cgltf_attribute_type_position?&target.p:a.type==cgltf_attribute_type_normal?&target.n:a.type==cgltf_attribute_type_tangent?&target.t:nullptr;
    if(!outData)continue;
    auto delta=read(a.data,3,xyz.count);if(delta.count!=xyz.count)fail("morph count mismatch");
    for(size_t v=0;v<delta.count;++v)outData->push_back(delta.xyz(v));
   }
  }
  const size_t count=p.indices?p.indices->count:xyz.count;
  if(count<3||count>maxTriangles*3)fail("invalid primitive index count");
  std::vector<unsigned> source(count);
  for(size_t j=0;j<count;++j){
   auto i=p.indices?cgltf_accessor_read_index(p.indices,j):j;
   if(i>=xyz.count)fail("vertex index out of range");source[j]=unsigned(i);
  }
  if(p.type==cgltf_primitive_type_triangles){if(count%3)fail("incomplete triangle");dst.indices=std::move(source);}
  else for(size_t i=2;i<count;++i){
   if(p.type==cgltf_primitive_type_triangle_fan)dst.indices.insert(dst.indices.end(),{source[0],source[i-1],source[i]});
   else if(i%2)dst.indices.insert(dst.indices.end(),{source[i-1],source[i-2],source[i]});
   else dst.indices.insert(dst.indices.end(),{source[i-2],source[i-1],source[i]});
  }
 }
 static std::vector<float> value(const Channel& c,double seconds){
  const auto last=std::upper_bound(c.keys.begin(),c.keys.end(),seconds);
  size_t b=std::min(size_t(last-c.keys.begin()),c.keys.size()-1),a=b?b-1:0;
  if(seconds>=c.keys.back())a=b=c.keys.size()-1;
  if(seconds<=c.keys.front())a=b=0;
  const bool cubic=c.interpolation==cgltf_interpolation_type_cubic_spline;
  auto at=[&](size_t k,unsigned lane,unsigned tangent){return c.values.words.at((k*(cubic?3:1)+tangent)*c.components+lane);};
  float dt=c.keys[b]-c.keys[a],t=a==b?0:float((seconds-c.keys[a])/dt);
  std::vector<float> q(c.components);
  for(unsigned j=0;j<c.components;++j){
   float x=at(a,j,cubic?1:0),y=at(b,j,cubic?1:0);
   if(a==b||c.interpolation==cgltf_interpolation_type_step)q[j]=x;
   else if(cubic){
    float t2=t*t,t3=t2*t;
    q[j]=(2*t3-3*t2+1)*x+(t3-2*t2+t)*dt*at(a,j,2)+(-2*t3+3*t2)*y+(t3-t2)*dt*at(b,j,0);
   }else q[j]=std::lerp(x,y,t);
  }
  if(c.path==cgltf_animation_path_type_rotation&&!cubic&&c.interpolation!=cgltf_interpolation_type_step&&a!=b){
   auto quat=[&](size_t i){return glm::normalize(glm::quat(at(i,3,0),at(i,0,0),at(i,1,0),at(i,2,0)));};
   auto r=glm::slerp(quat(a),quat(b),t);q={r.x,r.y,r.z,r.w};
  }
  return q;
 }
 std::vector<Triangle> sample(unsigned clip,double time)const{
  auto pose=nodes;
  if(clip<clips.size())for(const auto& c:clips[clip]){
   auto& n=pose[c.node];auto v=value(c,time);
   switch(c.path){
   case cgltf_animation_path_type_translation:n.pos=v3(v.data());break;
   case cgltf_animation_path_type_scale:n.scale=v3(v.data());break;
   case cgltf_animation_path_type_rotation:{glm::quat q(v[3],v[0],v[1],v[2]);n.rot=glm::length(q)>1e-7f?glm::normalize(q):glm::quat(1,0,0,0);break;}
   case cgltf_animation_path_type_weights:n.morph=std::move(v);break;
   default:break;
   }
  }
  std::vector<glm::mat4> world(pose.size(),glm::mat4(1));
  std::vector<unsigned char> marks(pose.size(),0);
  auto compute=[&](auto&& self,unsigned i,unsigned depth)->const glm::mat4&{
   if(depth>128||marks[i]==1)fail("cyclic or excessively deep glTF node hierarchy");
   if(marks[i]==2)return world[i];marks[i]=1;
   const auto& n=pose[i];
   const auto local=n.matrixOnly?n.matrix:glm::translate(glm::mat4(1),n.pos)*glm::mat4_cast(n.rot)*glm::scale(glm::mat4(1),n.scale);
   world[i]=n.parent<0?local:self(self,unsigned(n.parent),depth+1)*local;marks[i]=2;return world[i];
  };
  for(unsigned i=0;i<pose.size();++i)compute(compute,i,0);
  std::vector<Triangle> result;
  for(const auto& p:shapes){
   const auto& node=pose[p.node];std::vector<Vertex> verts=p.vertices;
   std::vector<glm::mat4> joints;
   if(node.skin>=0){
    const auto& skin=skins[size_t(node.skin)];
    for(size_t j=0;j<skin.joints.size();++j)joints.push_back(world[skin.joints[j]]*skin.bind[j]);
   }
   for(size_t j=0;j<verts.size();++j){
    auto& v=verts[j];glm::vec3 position=v3(v.position.data()),normal=v3(v.normal.data()),tangent=v3(v.tangent.data());
    for(size_t k=0;k<std::min(node.morph.size(),p.morphs.size());++k){
     if(!p.morphs[k].p.empty())position+=node.morph[k]*p.morphs[k].p[j];
     if(!p.morphs[k].n.empty())normal+=node.morph[k]*p.morphs[k].n[j];
     if(!p.morphs[k].t.empty())tangent+=node.morph[k]*p.morphs[k].t[j];
    }
    auto transform=world[p.node];
    if(!p.weights.empty()&&!p.weights[j].empty()){
     float sum=0;transform=glm::mat4(0);
     for(auto w:p.weights[j]){transform+=joints[w.joint]*w.weight;sum+=w.weight;}
     transform/=sum;
    }
    const auto lin=glm::mat3(transform);const float det=glm::determinant(lin);
    const auto normalMatrix=std::abs(det)>1e-12f?glm::transpose(glm::inverse(lin)):lin;
    v.position=out(glm::vec3(transform*glm::vec4(position,1)));
    v.normal=out(normalMatrix*normal);
    const auto tang=lin*tangent;v.tangent={tang.x,tang.y,tang.z,v.tangent[3]*(det<0?-1.f:1.f)};
   }
   if(p.indices.size()/3>maxTriangles-result.size())fail("triangle budget exceeded");
   const bool flip=p.weights.empty()&&glm::determinant(glm::mat3(world[p.node]))<0;
   for(size_t j=0;j<p.indices.size();j+=3)result.push_back({{verts[p.indices[j]],verts[p.indices[j+(flip?2:1)]],verts[p.indices[j+(flip?1:2)]]},p.part});
  }
  return result;
 }
};

std::shared_ptr<Gltf> openGltf(const fs::path& path,Asset& asset){
 std::unique_ptr<cgltf_data,decltype(&cgltf_free)> data(nullptr,cgltf_free);
 const auto abs=fs::canonical(path);
 auto bytes=file(abs,32*1024*1024);
 GFile state{abs.parent_path()};cgltf_options opts{};opts.file.read=readLocal;opts.file.user_data=&state;
 cgltf_data* d=nullptr;
 if(cgltf_parse(&opts,bytes.data(),bytes.size(),&d)!=cgltf_result_success)fail("invalid glTF container or JSON");
 data.reset(d);
 if(name(d->asset.version,"")!="2.0")fail("only glTF 2.0 is supported");
 const auto fileName=abs.generic_u8string();
 if(cgltf_load_buffers(&opts,d,reinterpret_cast<const char*>(fileName.c_str()))!=cgltf_result_success||cgltf_validate(d)!=cgltf_result_success)fail("glTF structure or buffers could not be validated");
 const std::vector<std::string_view> supported={"KHR_mesh_quantization","KHR_texture_transform","KHR_materials_unlit","KHR_materials_emissive_strength","KHR_materials_ior","KHR_materials_specular","KHR_materials_clearcoat","KHR_materials_sheen","KHR_materials_transmission","KHR_materials_volume","KHR_materials_iridescence","KHR_materials_anisotropy","KHR_materials_diffuse_transmission","KHR_materials_dispersion","KHR_materials_pbrSpecularGlossiness","KHR_materials_variants"};
 for(size_t i=0;i<d->extensions_required_count;++i)
  if(std::ranges::find(supported,d->extensions_required[i])==supported.end())fail("unsupported required extension "+std::string(d->extensions_required[i]));
 if(d->nodes_count>8192||d->skins_count>128||d->animations_count>128||d->meshes_count>1024)fail("scene resource budget exceeded");
 if(d->variants_count>128)fail("material variant budget exceeded");
 for(size_t i=0;i<d->variants_count;++i)asset.variants.push_back({name(d->variants[i].name,"Variant"),{}});
 auto g=std::make_shared<Gltf>();g->nodes.resize(d->nodes_count);
 auto nodeId=[&](const cgltf_node* n){return unsigned(n-d->nodes);};
 for(unsigned i=0;i<d->nodes_count;++i){
  const auto& n=d->nodes[i];auto& out=g->nodes[i];
  out.parent=n.parent?int(nodeId(n.parent)):-1;out.skin=n.skin?int(n.skin-d->skins):-1;out.matrixOnly=n.has_matrix;
  if(n.has_matrix)out.matrix=glm::make_mat4(n.matrix);
  if(n.has_translation)out.pos=v3(n.translation);
  if(n.has_scale)out.scale=v3(n.scale);
  if(n.has_rotation)out.rot=glm::normalize(glm::quat(n.rotation[3],n.rotation[0],n.rotation[1],n.rotation[2]));
  if(n.weights_count)out.morph.assign(n.weights,n.weights+n.weights_count);
  else if(n.mesh&&n.mesh->weights_count)out.morph.assign(n.mesh->weights,n.mesh->weights+n.mesh->weights_count);
 }
 for(size_t i=0;i<d->skins_count;++i){
  const auto& skin=d->skins[i];auto& out=g->skins.emplace_back();
  auto& rig=asset.rigs.emplace_back(Rig{name(skin.name,"glTF skin"),{}});
  for(size_t j=0;j<skin.joints_count;++j){out.joints.push_back(nodeId(skin.joints[j]));rig.joints.push_back(name(skin.joints[j]->name,"Joint"));}
  out.bind.assign(skin.joints_count,glm::mat4(1));
  if(skin.inverse_bind_matrices){
   auto matrix=read(skin.inverse_bind_matrices,16,8192);if(matrix.count!=skin.joints_count)fail("inverse bind matrix count mismatch");
   for(size_t j=0;j<matrix.count;++j)out.bind[j]=glm::make_mat4(matrix.words.data()+j*16);
  }
 }
 auto* scene=d->scene?d->scene:d->scenes_count?d->scenes:nullptr;
 std::vector<bool> emitted(d->nodes_count);
 size_t vertexBudget=0;
 auto emit=[&](auto&& self,const cgltf_node* n,unsigned depth)->void{
  auto i=nodeId(n);if(depth>128)fail("node hierarchy too deep");if(emitted[i])return;emitted[i]=true;
  if(n->has_mesh_gpu_instancing)fail("GPU instancing extension is not supported");
  if(n->mesh)for(size_t j=0;j<n->mesh->primitives_count;++j){
   const auto& p=n->mesh->primitives[j];
   const auto* positions=attr(p,cgltf_attribute_type_position);
   if(!positions||positions->count>maxTriangles*3-vertexBudget||g->shapes.size()>=1024)fail("mesh budget exceeded");
   vertexBudget+=positions->count;
   auto part=g->material(asset.model,p.material,abs.parent_path());
   part.name=name(n->name,name(n->mesh->name,"Mesh").c_str());
   if(p.material&&p.material->name)part.name+=" / "+std::string(p.material->name);
   const unsigned partId=unsigned(asset.model.parts.size()+1);
   for(size_t k=0;k<p.mappings_count;++k){
    const auto& mapping=p.mappings[k];
    auto alt=g->material(asset.model,mapping.material,abs.parent_path());alt.name=part.name;
    asset.variants.at(mapping.variant).replacements.emplace_back(partId,std::move(alt));
   }
   g->primitive(i,p,std::move(part),asset.model);
  }
  for(size_t j=0;j<n->children_count;++j)self(self,n->children[j],depth+1);
 };
 if(scene){for(size_t i=0;i<scene->nodes_count;++i)emit(emit,scene->nodes[i],0);}
 else for(size_t i=0;i<d->nodes_count;++i)if(!d->nodes[i].parent)emit(emit,d->nodes+i,0);
 for(size_t i=0;i<d->animations_count;++i){
  const auto& a=d->animations[i];auto& clip=g->clips.emplace_back();
  auto& summary=asset.clips.emplace_back(Clip{name(a.name,"Animation"),0});
  if(a.channels_count>16384)fail("animation channel budget exceeded");
  for(size_t j=0;j<a.channels_count;++j){
   const auto& c=a.channels[j];if(!c.target_node||!c.sampler)continue;
   auto times=read(c.sampler->input,1,100000);if(times.count==0)fail("empty animation sampler");
   for(size_t k=0;k<times.count;++k)if(times.words[k]<0||(k&&times.words[k]<=times.words[k-1]))fail("animation timestamps must increase");
   const auto iNode=nodeId(c.target_node);
   if(g->nodes[iNode].matrixOnly&&c.target_path!=cgltf_animation_path_type_weights)fail("animated transform node is encoded as a matrix");
   unsigned components=c.target_path==cgltf_animation_path_type_rotation?4:3;
   const bool weights=c.target_path==cgltf_animation_path_type_weights;
   if(weights){
    auto n=c.target_node;if(!n->mesh||!n->mesh->primitives_count)fail("weight channel has no morph targets");
    components=unsigned(n->mesh->primitives[0].targets_count);
   }
   auto out=read(c.sampler->output,weights?1:components,900000);
   const size_t expected=times.count*components*(c.sampler->interpolation==cgltf_interpolation_type_cubic_spline?3:1);
   if(!components||out.words.size()!=expected)fail("animation output count mismatch");
   summary.seconds=std::max(summary.seconds,double(times.words.back()));
   clip.push_back({iNode,c.target_path,c.sampler->interpolation,std::move(times.words),std::move(out),components});
  }
 }
 asset.model.triangles=g->sample(~0u,0);
 if(asset.model.triangles.empty())fail("scene has no renderable triangles");
 return g;
}

struct Fbx {
 struct Face {unsigned node,part;std::array<unsigned,3> corner;};
 std::shared_ptr<ufbx_scene> scene;
 std::vector<Face> topology;
 std::map<const ufbx_texture*,unsigned> textures;
 unsigned texture(Model& m,const ufbx_texture* t,const fs::path& parent){
  if(!t)return 0;
  if(t->type!=UFBX_TEXTURE_FILE&&t->file_textures.count)t=t->file_textures.data[0];
  if(auto old=textures.find(t);old!=textures.end())return old->second;
  Texture asset;
  if(t->content.size)asset=decode(t->content.data,t->content.size);
  else if(t->relative_filename.length){
   const auto raw=name(t->relative_filename,"");
   std::string relative=raw;std::replace(relative.begin(),relative.end(),'\\','/');
   if(relative.find(':')!=relative.npos)return 0;
   const auto candidate=parent/fs::path(relative);
   if(!fs::is_regular_file(candidate))return 0;
   const auto bytes=file(contained(parent,relative),16*1024*1024);asset=decode(bytes.data(),bytes.size());
  }else return 0;
  asset.wrapU=t->wrap_u==UFBX_WRAP_CLAMP?Wrap::clamp:Wrap::repeat;
  asset.wrapV=t->wrap_v==UFBX_WRAP_CLAMP?Wrap::clamp:Wrap::repeat;
  return textures[t]=addTexture(m,std::move(asset));
 }
 Part material(Model& target,const ufbx_material* m,const fs::path& root){
  Part p;
  if(!m)return p;
  const auto& c=m->pbr.base_color;
  if(c.has_value)p.color=out(c.value_vec3);
  else if(m->fbx.diffuse_color.has_value)p.color=out(m->fbx.diffuse_color.value_vec3);
  for(auto& x:p.color)x=std::clamp(x,0.f,1.f);
  if(m->pbr.roughness.has_value)p.roughness=std::clamp(float(m->pbr.roughness.value_real),0.f,1.f);
  if(m->pbr.metalness.has_value)p.metallic=std::clamp(float(m->pbr.metalness.value_real),0.f,1.f);
  p.maps[baseColor].texture=texture(target,c.texture?c.texture:m->fbx.diffuse_color.texture,root);
  p.maps[normal].texture=texture(target,m->pbr.normal_map.texture,root);
  return p;
 }
 std::vector<Triangle> extract(const ufbx_scene* frame)const{
  std::vector<Triangle> result;
  result.reserve(topology.size());
  for(const auto& f:topology){
   const auto* n=frame->nodes.data[f.node];const auto* m=n->mesh;
   if(!m)fail("FBX evaluation changed mesh type");
   const auto normalMatrix=ufbx_matrix_for_normals(&n->geometry_to_world);
   const auto& pos=m->skinned_position.exists?m->skinned_position:m->vertex_position;
   const auto& nor=m->skinned_normal.exists?m->skinned_normal:m->vertex_normal;
   Triangle t;t.part=f.part;
   for(unsigned j=0;j<3;++j){
    auto idx=f.corner[j];auto& v=t.corners[j];
    auto point=ufbx_get_vertex_vec3(&pos,idx);
    if(m->skinned_is_local||!m->skinned_position.exists)point=ufbx_transform_position(&n->geometry_to_world,point);
    v.position=out(point);
    if(nor.exists){
     auto q=ufbx_get_vertex_vec3(&nor,idx);
     if(m->skinned_is_local||!m->skinned_normal.exists)q=ufbx_transform_direction(&normalMatrix,q);
     v.normal=out(q);
    }
    if(m->vertex_uv.exists){auto q=ufbx_get_vertex_vec2(&m->vertex_uv,idx);v.uv={float(q.x),1.f-float(q.y)};}
    if(m->vertex_color.exists){auto q=ufbx_get_vertex_vec4(&m->vertex_color,idx);v.color={float(q.x),float(q.y),float(q.z),float(q.w)};}
   }
   result.push_back(t);
  }
  return result;
 }
 std::vector<Triangle> sample(unsigned clip,double time)const{
  auto* stack=scene->anim_stacks.data[clip];
  ufbx_evaluate_opts opts{};opts.evaluate_skinning=true;opts.temp_allocator.memory_limit=128*1024*1024;opts.result_allocator.memory_limit=128*1024*1024;
  ufbx_error error{};
  std::unique_ptr<ufbx_scene,decltype(&ufbx_free_scene)> frame(ufbx_evaluate_scene(scene.get(),stack->anim,stack->time_begin+time,&opts,&error),ufbx_free_scene);
  if(!frame)fail("FBX pose evaluation failed: "+name(error.description,"unknown error"));
  return extract(frame.get());
 }
};

std::shared_ptr<Fbx> openFbx(const fs::path& path,Asset& asset){
 const auto abs=fs::canonical(path);const auto bytes=file(abs,32*1024*1024);
 ufbx_load_opts opts{};opts.evaluate_skinning=true;opts.generate_missing_normals=true;
 opts.target_axes=ufbx_axes_right_handed_y_up;opts.target_unit_meters=1;opts.space_conversion=UFBX_SPACE_CONVERSION_ADJUST_TRANSFORMS;
 opts.temp_allocator.memory_limit=128*1024*1024;opts.result_allocator.memory_limit=128*1024*1024;
 ufbx_error error{};
 auto* source=ufbx_load_memory(bytes.data(),bytes.size(),&opts,&error);
 if(!source)fail("FBX import failed: "+name(error.description,"unknown error"));
 auto f=std::make_shared<Fbx>();f->scene={source,ufbx_free_scene};
 if(source->nodes.count>8192||source->anim_stacks.count>128||source->skin_deformers.count>128)fail("FBX scene budget exceeded");
 for(size_t i=0;i<source->nodes.count;++i){
  const auto* n=source->nodes.data[i];const auto* m=n->mesh;
  if(!m)continue;
  if(m->num_triangles>maxTriangles-f->topology.size()||m->max_face_triangles>maxTriangles)fail("FBX triangle budget exceeded");
  std::vector<uint32_t> tris(m->max_face_triangles*3);
  std::map<unsigned,unsigned> parts;
  for(size_t j=0;j<m->faces.count;++j){
   const auto face=m->faces.data[j];
   if(face.num_indices<3)continue;
   const unsigned mat=m->face_material.count>j?m->face_material.data[j]:0;
   unsigned part=0;if(auto old=parts.find(mat);old!=parts.end())part=old->second;
   else{
    if(asset.model.parts.size()>=1024)fail("FBX part budget exceeded");
    const auto* material=mat<n->materials.count?n->materials.data[mat]:mat<m->materials.count?m->materials.data[mat]:nullptr;
    auto p=f->material(asset.model,material,abs.parent_path());
    p.name=name(n->name,"Mesh");if(material)p.name+=" / "+name(material->name,"Material");
    asset.model.parts.push_back(std::move(p));parts[mat]=part=unsigned(asset.model.parts.size());
   }
   const auto count=ufbx_triangulate_face(tris.data(),tris.size(),m,face);
   for(unsigned k=0;k<count;++k)f->topology.push_back({unsigned(i),part,{tris[k*3],tris[k*3+1],tris[k*3+2]}});
  }
 }
 for(auto* s:source->skin_deformers){
  Rig rig{name(s->name,"FBX skin"),{}};
  for(auto* c:s->clusters)if(c->bone_node)rig.joints.push_back(name(c->bone_node->name,"Joint"));
  asset.rigs.push_back(std::move(rig));
 }
 for(auto* s:source->anim_stacks)asset.clips.push_back({name(s->name,"Animation"),std::max(0.,s->time_end-s->time_begin)});
 asset.model.triangles=f->extract(source);
 if(asset.model.triangles.empty())fail("FBX has no renderable triangles");
 return f;
}
}

Asset openAsset(const std::filesystem::path& path){
 Asset result;
 auto extension=path.extension().string();
 for(auto& c:extension)c=char(std::tolower(static_cast<unsigned char>(c)));
 auto impl=std::make_shared<Asset::Source>();
 if(extension==".gltf"||extension==".glb"){
  auto source=openGltf(path,result);
  impl->sample=[source=std::move(source)](unsigned clip,double t){return source->sample(clip,t);};
 }else if(extension==".fbx"){
  auto source=openFbx(path,result);
  impl->sample=[source=std::move(source)](unsigned clip,double t){return source->sample(clip,t);};
 }else fail("expected a .glb, .gltf or .fbx model");
 result.source_=std::move(impl);return result;
}
Model Asset::variant(unsigned index)const{
 if(index>=variants.size())throw std::out_of_range("Invalid material variant");
 Model result=model;
 for(const auto& [id,material]:variants[index].replacements)result.parts.at(id-1)=material;
 return result;
}
std::vector<Triangle> Asset::pose(unsigned clip,double seconds,bool loop)const{
 if(clip>=clips.size()||!source_||!std::isfinite(seconds))throw std::invalid_argument("Invalid asset clip or playback time");
 const double end=clips[clip].seconds;
 double time=end>0&&loop?std::fmod(seconds,end):std::clamp(seconds,0.,end);
 if(time<0)time+=end;
 return source_->sample(clip,time);
}
Model loadGlb(const std::filesystem::path& path){
 return openAsset(path).model;
}
}
