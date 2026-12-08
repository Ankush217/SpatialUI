#include <SpatialUI/Tensor/Image.hpp>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <array>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

namespace spatialui::tensor::image {
void validate(const Pixels& p){
 if(p.width==0||p.height==0||p.width>maxEdge||p.height>maxEdge||
    p.rgba.size()!=std::size_t(p.width)*p.height)
  throw std::invalid_argument("Invalid Tensor image dimensions or pixel count");
}
std::vector<std::uint32_t> pack(std::span<const Pixels> images){
 if(images.size()>maxImages)throw std::length_error("Tensor image slot limit exceeded");
 std::size_t size=0;
 for(const auto& p:images){
  validate(p);
  size+=p.rgba.size();
  if(size>maxPixels)throw std::length_error("Tensor image texel budget exceeded");
 }
 constexpr std::size_t header=1+maxImages*3;
 std::vector<std::uint32_t> words(header);
 words.reserve(header+size);words[0]=std::uint32_t(images.size());
 for(std::size_t i=0;i<images.size();++i){
  const auto& p=images[i];const auto j=1+i*3;
  words[j]=p.width;words[j+1]=p.height;words[j+2]=std::uint32_t(words.size());
  words.insert(words.end(),p.rgba.begin(),p.rgba.end());
 }
 return words;
}
Pixels load(const std::filesystem::path& path){
 if(std::filesystem::file_size(path)>32*1024*1024)
  throw std::length_error("Tensor image file exceeds 32 MiB");
 std::ifstream in(path,std::ios::binary);
 std::array<char,8> header{};
 if(!in.read(header.data(),header.size()))throw std::runtime_error("Cannot read Tensor image");
 const char* type=nullptr;
 if(std::string_view(header.data(),header.size())=="\x89PNG\r\n\x1a\n")type="png";
 else if(static_cast<unsigned char>(header[0])==0xff&&static_cast<unsigned char>(header[1])==0xd8)type="jpeg";
 if(!type)throw std::invalid_argument("Tensor image must be PNG or JPEG");
 auto freeError=[](GError* e){if(e)g_error_free(e);};
 GError* err=nullptr;
 auto unref=[](GdkPixbufLoader* p){if(p)g_object_unref(p);};
 std::unique_ptr<GdkPixbufLoader,decltype(unref)> loader(gdk_pixbuf_loader_new_with_type(type,&err),unref);
 if(!loader){
  std::unique_ptr<GError,decltype(freeError)> guard(err,freeError);
  throw std::runtime_error(err?err->message:"Cannot open GDK image decoder");
 }
 bool oversized=false;
 g_signal_connect(loader.get(),"size-prepared",G_CALLBACK(+[](GdkPixbufLoader* l,int w,int h,gpointer p){
  if(w<=0||h<=0||w>int(maxEdge)||h>int(maxEdge)){
   *static_cast<bool*>(p)=true;gdk_pixbuf_loader_set_size(l,1,1);
  }
 }),&oversized);
 in.seekg(0);
 std::array<char,16384> chunk{};
 std::string error;
 std::size_t bytes=0;
 while(in&&!oversized&&error.empty()){
  in.read(chunk.data(),chunk.size());const auto count=in.gcount();
  if(!count)break;
  bytes+=std::size_t(count);
  if(bytes>32*1024*1024){error="Tensor image file exceeds 32 MiB";break;}
  if(!gdk_pixbuf_loader_write(loader.get(),reinterpret_cast<const guchar*>(chunk.data()),gsize(count),&err)){
   error=err?err->message:"Cannot decode Tensor image";freeError(err);err=nullptr;
  }
 }
 if(!gdk_pixbuf_loader_close(loader.get(),&err)&&error.empty())error=err?err->message:"Incomplete Tensor image";
 freeError(err);
 if(oversized)throw std::length_error("Tensor image dimensions exceed 2048 pixels");
 if(!error.empty())throw std::runtime_error(error);
 auto* decoded=gdk_pixbuf_loader_get_pixbuf(loader.get());
 if(!decoded||in.bad())throw std::runtime_error("Cannot decode Tensor image");
 Pixels result{unsigned(gdk_pixbuf_get_width(decoded)),unsigned(gdk_pixbuf_get_height(decoded)),{}};
 const auto* pixels=gdk_pixbuf_read_pixels(decoded);
 const auto stride=gdk_pixbuf_get_rowstride(decoded),channels=gdk_pixbuf_get_n_channels(decoded);
 result.rgba.reserve(std::size_t(result.width)*result.height);
 for(unsigned y=0;y<result.height;++y)for(unsigned x=0;x<result.width;++x){
  const auto* row=pixels+y*stride+x*channels;
  result.rgba.push_back(rgba(row[0],row[1],row[2],channels==4?row[3]:255));
 }
 validate(result);return result;
}
}
