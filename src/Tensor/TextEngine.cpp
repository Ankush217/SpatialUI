#include "TextEngine.hpp"
#include <pango/pangoft2.h>
#include <pango/pangofc-font.h>
#include <fontconfig/fontconfig.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>

namespace spatialui::tensor {
namespace {
constexpr unsigned capacity=512,first=152,rows=64,runLimit=96,runHeader=40,runWords=runHeader+runLimit*3;
uint32_t bits(float f){return std::bit_cast<uint32_t>(f);}
const char* bytes(std::string_view t){return t.empty()?"":t.data();}
}
void validUtf8(std::string_view t){
 if(t.size()>384)throw std::length_error("UTF-8 caption exceeds 384 bytes");
 if(!g_utf8_validate(bytes(t),gssize(t.size()),nullptr))throw std::invalid_argument("Invalid UTF-8 caption");
 const char* p=bytes(t);
 while(p<bytes(t)+t.size()){
  auto c=g_utf8_get_char(p);if(c<32||c==127||c==0x2028||c==0x2029)throw std::invalid_argument("Single-line captions cannot contain controls");
  p=g_utf8_next_char(p);
 }
}
std::vector<std::size_t> documentGraphemes(std::string_view t){
 const char* start=bytes(t);
 const auto count=g_utf8_strlen(start,gssize(t.size()));
 std::vector<PangoLogAttr> attrs(std::size_t(count+1));
 pango_get_log_attrs(start,int(t.size()),-1,pango_language_get_default(),attrs.data(),int(attrs.size()));
 std::vector<std::size_t> result;
 const char* p=start;
 for(std::size_t i=0;i<attrs.size();i++){
  if(attrs[i].is_cursor_position||i==0||i+1==attrs.size())result.push_back(std::size_t(p-start));
  if(i+1<attrs.size())p=g_utf8_next_char(p);
 }
 return result;
}
std::vector<std::size_t> graphemes(std::string_view t){validUtf8(t);return documentGraphemes(t);}

namespace {
struct ShapedLayout {
 PangoLayout* ptr;
 ShapedLayout(PangoContext* context,PangoFontDescription* font,std::string_view t,
              std::span<const StyledRange> styles,bool multiline=false):ptr(pango_layout_new(context)){
  pango_layout_set_font_description(ptr,font);
  pango_layout_set_single_paragraph_mode(ptr,!multiline);
  pango_layout_set_text(ptr,bytes(t),int(t.size()));
  if(!styles.empty()){
   auto* attrs=pango_attr_list_new();
   for(auto r:styles){
    auto add=[&](PangoAttribute* attr){
     attr->start_index=unsigned(r.begin);attr->end_index=unsigned(r.end);
     pango_attr_list_insert(attrs,attr);
    };
    if(unsigned(r.style)&unsigned(TextStyle::bold))add(pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    if(unsigned(r.style)&unsigned(TextStyle::italic))add(pango_attr_style_new(PANGO_STYLE_ITALIC));
    if(unsigned(r.style)&unsigned(TextStyle::monospace))add(pango_attr_family_new("monospace"));
    if(unsigned(r.style)&unsigned(TextStyle::underline))add(pango_attr_underline_new(PANGO_UNDERLINE_SINGLE));
   }
   pango_layout_set_attributes(ptr,attrs);pango_attr_list_unref(attrs);
  }
 }
 ~ShapedLayout(){g_object_unref(ptr);}
};
}

struct TextEngine::Impl {
 glass::Runtime& runtime;
 PangoFontMap* map=nullptr;
 PangoContext* context=nullptr;
 PangoFontDescription* font=nullptr;
 std::map<std::pair<PangoFont*,uint32_t>,uint32_t> cache;
 std::vector<PangoFont*> refs;
 unsigned next=first;
 Impl(glass::Runtime& r):runtime(r){}
 ~Impl(){
  for(auto* f:refs)g_object_unref(f);
  if(font)pango_font_description_free(font);
  if(context)g_object_unref(context);
  if(map)g_object_unref(map);
 }
 void init(const std::filesystem::path& folder){
  map=pango_ft2_font_map_new();if(!map)throw std::runtime_error("No Pango font map");
#ifdef _WIN32
  // A staged Windows app has no MSYS2 fontconfig installation. Use the
  // app-local families instead of depending on a machine-wide fonts.conf.
  FcConfig* config=FcConfigCreate();
#else
  FcConfig* config=FcInitLoadConfigAndFonts();
  if(!config)config=FcConfigCreate();
#endif
  if(config){
   for(const char* n:{"Inter.ttf","fonts/NotoSansArabic-Regular.ttf","fonts/NotoSansBengali-Regular.ttf","fonts/NotoSansHebrew-Regular.ttf"}){
    const auto path=folder/n;
    const auto f=path.u8string();if(std::filesystem::exists(path))FcConfigAppFontAddFile(config,reinterpret_cast<const FcChar8*>(f.c_str()));
   }
   pango_fc_font_map_set_config(PANGO_FC_FONT_MAP(map),config);FcConfigDestroy(config);
  }
  context=pango_font_map_create_context(map);font=pango_font_description_from_string("Inter, Noto Sans Bengali, Noto Sans Arabic, Noto Sans Hebrew, sans-serif");
  pango_font_description_set_absolute_size(font,44*PANGO_SCALE);
 }
 uint32_t glyph(PangoFont* f,uint32_t id){
  if(!f||id==PANGO_GLYPH_EMPTY)return 0;
  if(id&PANGO_GLYPH_UNKNOWN_FLAG)return unsigned('?');
  const auto key=std::make_pair(f,id);
  if(auto found=cache.find(key);found!=cache.end())return found->second;
  if(next>=capacity)return unsigned('?');
  auto face=pango_fc_font_lock_face(PANGO_FC_FONT(f));if(!face)return unsigned('?');
  struct Lock{PangoFcFont* f;~Lock(){pango_fc_font_unlock_face(f);}} lock{PANGO_FC_FONT(f)};
  if(FT_Load_Glyph(face,id,FT_LOAD_DEFAULT)||FT_Render_Glyph(face->glyph,FT_RENDER_MODE_NORMAL))return unsigned('?');
  auto& g=*face->glyph;const auto& b=g.bitmap;
  if(b.width==0||b.rows==0)return 0;
  if(b.pixel_mode!=FT_PIXEL_MODE_GRAY)return unsigned('?');
  std::array<uint32_t,8> meta{std::min(b.width,rows),std::min(b.rows,rows),std::bit_cast<uint32_t>(int32_t(g.bitmap_left)),std::bit_cast<uint32_t>(int32_t(g.bitmap_top)),uint32_t(std::max(0l,g.advance.x/64)),0,0,0};
  std::array<uint32_t,1024> bitmap{};
  const auto pitch=uint32_t(std::abs(b.pitch));
  for(unsigned y=0;y<meta[1];y++)for(unsigned x=0;x<meta[0];x++){
   const unsigned q=y*64+x,src=b.pitch<0?b.rows-1-y:y;
   bitmap[q/4]|=uint32_t(b.buffer[src*pitch+x])<<((q%4)*8);
  }
  const auto index=next++;
  runtime.updateFont(8*index,meta);runtime.updateFont(8*capacity+1024*index,bitmap);
  refs.push_back(PANGO_FONT(g_object_ref(f)));cache.emplace(key,index);
  return index;
 }
};
TextEngine::TextEngine(glass::Runtime& r,const std::filesystem::path& folder):p_(std::make_unique<Impl>(r)){p_->init(folder);}
TextEngine::~TextEngine()=default;
std::vector<uint32_t> TextEngine::shape(std::string_view t,int caret,int anchor,int preeditEnd,
                                        std::span<const StyledRange> styles,bool document,bool hideCaret){
 validUtf8(t);
 std::vector<uint32_t> data(runWords,0);
 ShapedLayout layout{p_->context,p_->font,t,styles};
 data[6]=(document?1u:0u)|(hideCaret?2u:0u);
 PangoRectangle logical{};pango_layout_get_extents(layout.ptr,nullptr,&logical);
 data[1]=bits(float(logical.width)/PANGO_SCALE);
 if(caret>=0){
  PangoRectangle cursor{};pango_layout_get_cursor_pos(layout.ptr,caret,&cursor,nullptr);data[2]=1;data[3]=bits(float(cursor.x)/PANGO_SCALE);
  auto ranges=[&](int a,int b,unsigned start,unsigned limit){
   if(a==b||a<0||b<0)return 0u;
   int* xs=nullptr,n=0;auto* line=pango_layout_get_line_readonly(layout.ptr,0);
   pango_layout_line_get_x_ranges(line,std::min(a,b),std::max(a,b),&xs,&n);
   const unsigned count=std::min(unsigned(n),limit);
   for(unsigned j=0;j<count*2;j++)data[start+j]=bits(float(xs[j])/PANGO_SCALE);
   g_free(xs);return count;
  };
  data[4]=ranges(caret,anchor,8,10);
  data[5]=ranges(caret,preeditEnd,28,6);
 }
 struct Iter {PangoLayoutIter* ptr;~Iter(){pango_layout_iter_free(ptr);} } iter{pango_layout_get_iter(layout.ptr)};
 unsigned count=0;
 do{
  auto* run=pango_layout_iter_get_run_readonly(iter.ptr);if(!run)continue;
  PangoRectangle ext{};pango_layout_iter_get_run_extents(iter.ptr,nullptr,&ext);
  float x=float(ext.x)/PANGO_SCALE;
  for(int i=0;i<run->glyphs->num_glyphs;i++){
   auto& item=run->glyphs->glyphs[i];
   const auto idx=p_->glyph(run->item->analysis.font,item.glyph);
   if((idx||(!styles.empty()&&item.geometry.width>0))&&count<runLimit){
    auto at=runHeader+count++*3;
    data[at]=idx;data[at+1]=bits(x+float(item.geometry.x_offset)/PANGO_SCALE);
    auto cluster=std::size_t(run->item->offset+run->glyphs->log_clusters[i]);
    for(auto style:styles)if(cluster>=style.begin&&cluster<style.end&&(unsigned(style.style)&unsigned(TextStyle::underline))){
     unsigned advance=unsigned(std::clamp(item.geometry.width*16/PANGO_SCALE,0,2047));
     data[at]|=512u|(advance<<10);break;
    }
    data[at+2]=bits(-float(item.geometry.y_offset)/PANGO_SCALE);
   }
   x+=float(item.geometry.width)/PANGO_SCALE;
  }
 }while(pango_layout_iter_next_run(iter.ptr));
 data[0]=count;return data;
}
std::vector<DocumentLine> TextEngine::wrap(std::string_view value,std::span<const StyledRange> styles,float width){
 ShapedLayout layout{p_->context,p_->font,value,styles,true};
 pango_layout_set_wrap(layout.ptr,PANGO_WRAP_WORD_CHAR);
 pango_layout_set_width(layout.ptr,int(width*PANGO_SCALE));
 std::vector<DocumentLine> result;
 const auto boundaries=documentGraphemes(value);
 for(auto* at=pango_layout_get_lines_readonly(layout.ptr);at;at=at->next){
  auto* line=static_cast<PangoLayoutLine*>(at->data);
  std::size_t begin=line->start_index,end=begin+line->length;
  std::vector<std::size_t> glyphs;
  for(auto* at=line->runs;at;at=at->next){
   auto* run=static_cast<PangoLayoutRun*>(at->data);
   for(int i=0;i<run->glyphs->num_glyphs;++i)
    glyphs.push_back(std::size_t(run->item->offset+run->glyphs->log_clusters[i]));
  }
  std::sort(glyphs.begin(),glyphs.end());
  // Pango makes normal word/character wrapping decisions. Apply the shader's
  // fixed record limit only when necessary, preferring word boundaries.
  auto count=[&](std::size_t a,std::size_t b){
   return std::lower_bound(glyphs.begin(),glyphs.end(),b)-std::lower_bound(glyphs.begin(),glyphs.end(),a);
  };
  while(begin<end){
   if(end-begin<=Scene::maxTextBytes&&count(begin,end)<=runLimit){
    result.push_back({begin,end});break;
   }
   auto first=std::upper_bound(boundaries.begin(),boundaries.end(),begin);
   auto limit=std::upper_bound(first,boundaries.end(),std::min(end,begin+Scene::maxTextBytes));
   auto last=std::find_if(first,limit,[&](auto v){return count(begin,v)>runLimit;});
   if(first==last){result.push_back({begin,*first,true});begin=*first;continue;}
   auto cut=*std::prev(last);
   for(auto candidate=std::prev(last);candidate!=first;--candidate){
    auto previous=g_utf8_prev_char(bytes(value)+*candidate);
    if(g_unichar_isspace(g_utf8_get_char(previous))){cut=*candidate;break;}
   }
   result.push_back({begin,cut});begin=cut;
  }
  if(!line->length)result.push_back({begin,end});
 }
 return result;
}
float TextEngine::caretX(std::string_view t,std::span<const StyledRange> styles,std::size_t index){
 ShapedLayout layout{p_->context,p_->font,t,styles};
 PangoRectangle pos{};pango_layout_get_cursor_pos(layout.ptr,int(index),&pos,nullptr);
 return float(pos.x)/PANGO_SCALE;
}
std::optional<std::size_t> TextEngine::visualStep(std::string_view t,std::span<const StyledRange> styles,std::size_t at,int step){
 ShapedLayout layout{p_->context,p_->font,t,styles};
 int index=0,trailing=0;
 pango_layout_move_cursor_visually(layout.ptr,TRUE,int(at),0,step,&index,&trailing);
 if(index<0||index>int(t.size()))return {};
 const auto* start=bytes(t);
 const auto* found=start+index;
 while(trailing--&&found<start+t.size())found=g_utf8_next_char(found);
 const auto g=graphemes(t);auto where=std::lower_bound(g.begin(),g.end(),std::size_t(found-start));
 return where==g.end()?t.size():*where;
}
std::size_t TextEngine::indexAtX(std::string_view t,std::span<const StyledRange> styles,float x){
 ShapedLayout layout{p_->context,p_->font,t,styles};
 auto* line=pango_layout_get_line_readonly(layout.ptr,0);
 int index=0,trailing=0;
 pango_layout_line_x_to_index(line,int(x*PANGO_SCALE),&index,&trailing);
 const auto* first=bytes(t);
 const auto* found=first+index;
 while(trailing--&&found<first+t.size())found=g_utf8_next_char(found);
 const auto g=graphemes(t);auto where=std::lower_bound(g.begin(),g.end(),std::size_t(found-first));
 return where==g.end()?t.size():*where;
}

}
