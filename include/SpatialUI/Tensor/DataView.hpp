#pragma once
#include "Recipes.hpp"
#include "Scroll.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
namespace spatialui::tensor::data {
using RowId=std::uint64_t; // Application data identity, never encoded into a float tensor cell.
struct Column {
 std::string name;
 bool editable=true;
 // Optional strict weak ordering (numeric, locale-aware, etc.); default is ASCII-case-insensitive text.
 std::function<bool(std::string_view,std::string_view)> less{};
};
struct Row { RowId id=0,parent=0; std::vector<std::string> cells; };
inline bool validText(std::string_view s){
 // Single-line data columns use the shared caption resource's UTF-8 budget.
 if(s.size()>Scene::maxTextBytes)return false;
 for(std::size_t i=0;i<s.size();){
  auto c=static_cast<unsigned char>(s[i++]);
  if(c<0x80){if(c<0x20||c==0x7f)return false;continue;}
  unsigned n=0; unsigned cp=0,min=0;
  if(c>=0xc2&&c<=0xdf){n=1;cp=c&31;min=0x80;}
  else if(c>=0xe0&&c<=0xef){n=2;cp=c&15;min=0x800;}
  else if(c>=0xf0&&c<=0xf4){n=3;cp=c&7;min=0x10000;}
  else return false;
  if(n>s.size()-i)return false;
  while(n--){auto t=static_cast<unsigned char>(s[i++]);if((t&0xc0)!=0x80)return false;cp=(cp<<6)|(t&63);}
  if(cp<min||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff)||(cp>=0x80&&cp<=0x9f)||cp==0x2028||cp==0x2029)return false;
 }
 return true;
}
class Model {
 std::vector<Column> columns_;
 std::vector<Row> rows_;
 std::unordered_map<RowId,std::size_t> index_;
 std::unordered_map<RowId,std::vector<RowId>> children_;
 std::uint64_t revision_=1;
public:
 Model(std::vector<Column> columns,std::vector<Row> rows={}):columns_(std::move(columns)){
  if(columns_.empty())throw std::invalid_argument("Data view model needs columns");
  for(const auto& c:columns_)if(!validText(c.name))throw std::invalid_argument("Invalid data column name");
  replaceRows(std::move(rows));
 }
 // Replaces a data snapshot atomically. Stable RowIds preserve selection across snapshots.
 void replaceRows(std::vector<Row> rows){
  std::unordered_map<RowId,std::size_t> index;
  std::unordered_map<RowId,std::vector<RowId>> children;
  index.reserve(rows.size());
  for(std::size_t i=0;i<rows.size();++i){
   const auto& r=rows[i];
   if(!r.id||!index.emplace(r.id,i).second||r.cells.size()!=columns_.size())throw std::invalid_argument("Invalid data row");
   for(const auto& s:r.cells)if(!validText(s))throw std::invalid_argument("Invalid data cell");
   children[r.parent].push_back(r.id);
  }
  for(const auto& r:rows)if(r.parent&&!index.contains(r.parent))throw std::invalid_argument("Missing data row parent");
  std::vector<unsigned char> seen(rows.size(),0);
  for(std::size_t n=0;n<rows.size();++n){
   std::size_t i=n;
   while(seen[i]==0){
    seen[i]=1;const auto p=rows[i].parent;if(!p){i=rows.size();break;}i=index.at(p);
   }
   if(i!=rows.size()&&seen[i]==1)throw std::invalid_argument("Data row parent cycle");
   for(i=n;i<rows.size()&&seen[i]==1;){
    seen[i]=2;const auto p=rows[i].parent;if(!p)break;i=index.at(p);
   }
  }
  rows_=std::move(rows);index_=std::move(index);children_=std::move(children);++revision_;
 }
 [[nodiscard]] const std::vector<Column>& columns()const noexcept{return columns_;}
 [[nodiscard]] const std::vector<Row>& rows()const noexcept{return rows_;}
 [[nodiscard]] const Row* find(RowId id)const{auto i=index_.find(id);return i==index_.end()?nullptr:&rows_[i->second];}
 [[nodiscard]] const std::vector<RowId>& children(RowId parent)const{
  static const std::vector<RowId> empty;auto p=children_.find(parent);return p==children_.end()?empty:p->second;
 }
 [[nodiscard]] std::uint64_t revision()const noexcept{return revision_;}
 // Read-only columns prohibit end-user editing, not application data updates.
 bool setCell(RowId row,std::size_t column,std::string value){
  auto i=index_.find(row);
  if(i==index_.end()||column>=columns_.size()||!validText(value))return false;
  auto& old=rows_[i->second].cells[column];
  if(old!=value){old=std::move(value);++revision_;}return true;
 }
};
enum class Mode {list,tree,table};
struct Options {
 Mode mode=Mode::table;
 recipe::Bounds bounds{};
 unsigned visibleRows=6;
 uint32_t group=0, actionBase=120;
 bool pinned=false;
 bool elasticSpacing=false; // preserve compact legacy layout unless enabled
};
struct Position {RowId row=0;std::size_t column=0;friend bool operator==(const Position&,const Position&)=default;};
struct VisibleRow {RowId row=0;unsigned depth=0;};
class View {
 struct Cell {Id id=0;Text text=0;};
 struct EditingCell {Position logical;Cell physical;std::string initial;};
 std::shared_ptr<Model> model_;
 Options opts_;
 Cell panel_,status_,up_,down_,edit_,filterBox_;
 std::vector<Cell> cells_,headers_;
 std::vector<Position> mapping_;
 std::vector<VisibleRow> visible_;
 std::unordered_set<RowId> expanded_;
 std::optional<std::size_t> sortColumn_;
 std::optional<EditingCell> editing_;
 bool ascending_=true,filtering_=false,jumping_=false,shown_=true;
 std::uint64_t revision_=0;
 std::string filter_;
 Position chosen_{};
 std::size_t first_=0;
 scroll::Axis scroll_;
 scroll::PushPull neighbors_;
 uint64_t consumedFrame_=0;
 Position pressed_{};
 uint64_t pressFrame_=0;
 void snap(std::size_t first){neighbors_.reset();scroll_.limit(double(maxFirst()));scroll_.seek(double(first),true);first_=scroll_.first();}
 [[nodiscard]] float rowGap(float pitch)const noexcept{return opts_.elasticSpacing?std::clamp(pitch*.30f,3.f,14.f):3.f;}
 [[nodiscard]] scroll::Viewport viewport()const{
  const auto b=opts_.bounds;const auto left=b.x-b.width*.5f,top=b.y-b.height*.5f+59;
  return {left+8,top,left+b.width-8,top+b.height-92};
 }
 static std::string fold(std::string_view text){
  std::string out(text);for(char& c:out)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return out;
 }
 static std::string prefix(std::string_view s,std::size_t max){
  if(s.size()<=max)return std::string(s);
  if(max<3)return {};
  max-=3;while(max&&(static_cast<unsigned char>(s[max])&192)==128)--max;
  return std::string(s.substr(0,max))+"…";
 }
 uint32_t action(unsigned i)const{return opts_.actionBase+i;}
 Cell control(Scene& scene,recipe::Bounds bounds,std::string_view label,uint32_t actionCode,Role role,Material surface){
  const auto text=scene.text(label);
  auto e=recipe::button(bounds,text,actionCode,surface);
  set(e,field::group,float(opts_.group));set(e,field::pinned,float(opts_.pinned));
  set(e,field::role,float(role));set(e,field::fontSize,14);
  set(e,field::align,float(Align::left));
  return {scene.add(e),text};
 }
 void rebuild(){
  visible_.clear();
  std::unordered_set<RowId> matches;
  if(!filter_.empty()){
   const auto query=fold(filter_);
   for(const auto& r:model_->rows()){
    if(std::none_of(r.cells.begin(),r.cells.end(),[&](const std::string& s){return fold(s).find(query)!=std::string::npos;}))continue;
    matches.insert(r.id);
    if(opts_.mode==Mode::tree)for(auto p=r.parent;p;){
     // An already-added ancestor has already had its own ancestors added.
     if(!matches.insert(p).second)break;p=model_->find(p)->parent;
    }
   }
  }
  auto sort=[&](std::vector<RowId>& v){
   if(!sortColumn_)return;
   // Compare case-insensitively for ASCII while leaving non-ASCII UTF-8 intact.
   const auto less=[](std::string_view a,std::string_view b){
    auto foldChar=[](unsigned char c){return c>='A'&&c<='Z'?c+32:int(c);};
    return std::lexicographical_compare(a.begin(),a.end(),b.begin(),b.end(),[&](char x,char y){return foldChar(x)<foldChar(y);});
   };
   auto at=*sortColumn_;
   std::stable_sort(v.begin(),v.end(),[&](RowId x,RowId y){
    const auto& a=model_->find(x)->cells[at];const auto& b=model_->find(y)->cells[at];
    const auto& custom=model_->columns()[at].less;
    if(custom)return ascending_?custom(a,b):custom(b,a);
    return ascending_?less(a,b):less(b,a);
   });
  };
  if(opts_.mode==Mode::tree){
   std::vector<VisibleRow> pending;
   auto push=[&](RowId parent,unsigned depth){
    auto c=model_->children(parent);sort(c);
    for(auto i=c.rbegin();i!=c.rend();++i)if(filter_.empty()||matches.contains(*i))pending.push_back({*i,depth});
   };
   push(0,0);
   while(!pending.empty()){
    auto entry=pending.back();pending.pop_back();
    visible_.push_back(entry);
    if(expanded_.contains(entry.row)||!filter_.empty())push(entry.row,entry.depth+1);
   }
  }else{
   std::vector<RowId> ids;ids.reserve(model_->rows().size());
   for(const auto& r:model_->rows())if(filter_.empty()||matches.contains(r.id))ids.push_back(r.id);
   sort(ids);for(auto id:ids)visible_.push_back({id,0});
  }
  if(!model_->find(chosen_.row))chosen_={};
  scroll_.limit(double(maxFirst()));first_=scroll_.first();revision_=model_->revision();
 }
 [[nodiscard]] std::size_t maxFirst()const noexcept{return visible_.size()>opts_.visibleRows?visible_.size()-opts_.visibleRows:0;}
 [[nodiscard]] std::size_t cols()const noexcept{return model_->columns().size();}
 [[nodiscard]] std::optional<VisibleRow> at(unsigned slot)const{
  if(slot<=opts_.visibleRows&&first_+slot<visible_.size())return visible_[first_+slot];return {};
 }
 static void caption(Window& w,Cell cell,std::string_view s){if(w.caption(cell.text)!=s)w.setCaption(cell.text,s);}
 void resolveEdit(Window& w,bool stop){
  if(jumping_&&(stop||w.editing()!=status_.id)){
   if(w.editing()==status_.id)w.finishEdit(true);
   auto raw=w.caption(status_.text);std::size_t destination=0;
   if(!raw.empty()&&std::all_of(raw.begin(),raw.end(),[](char c){return c>='0'&&c<='9';})){
    for(char c:raw){
     const auto digit=std::size_t(c-'0');
     if(destination>(std::numeric_limits<std::size_t>::max()-digit)/10){destination=std::numeric_limits<std::size_t>::max();break;}
     destination=destination*10+digit;
    }
    if(destination)snap(std::min(destination-1,maxFirst()));
   }
   jumping_=false;
  }
  if(filtering_&&(stop||w.editing()!=filterBox_.id)){
   if(w.editing()==filterBox_.id)w.finishEdit(true);
   filter_=w.caption(filterBox_.text);snap(0);revision_=0;filtering_=false;
  }
  if(editing_&&(stop||w.editing()!=editing_->physical.id)){
   const auto e=std::move(*editing_);editing_.reset();
   if(w.editing()==e.physical.id)w.finishEdit(true);
   // Do not overwrite a concurrent application-side row edit.
   const auto* current=model_->find(e.logical.row);
   if(current&&current->cells[e.logical.column]==e.initial)
    model_->setCell(e.logical.row,e.logical.column,std::string(w.caption(e.physical.text)));
  }
 }
 void beginFilter(Window& w){
  resolveEdit(w,true);caption(w,filterBox_,filter_);w.beginEdit(filterBox_.id);filtering_=true;
 }
public:
 View(Scene& scene,std::shared_ptr<Model> model,Options opts):model_(std::move(model)),opts_(opts){
  const auto b=opts.bounds;
  if(!model_||!opts.visibleRows||opts.visibleRows>32||cols()>12||!std::isfinite(b.width)||!std::isfinite(b.height)||
     b.height<92.f+20.f*opts.visibleRows||b.width<std::max(206.f,62.f*float(cols()))||opts.actionBase>65000u||opts.actionBase==0)
   throw std::invalid_argument("Invalid data view geometry or capacity");
  // Scene is small and copyable; stage pool allocation to avoid leaving a partial view on failure.
  Scene s=scene;
  const auto xt=b.x-b.width*.5f,yt=b.y-b.height*.5f;
  panel_=control(s,b,"",0,opts.mode==Mode::tree?Role::tree:Role::list,Material::opaque);
  filterBox_=control(s,{xt+(b.width-112.f)*.5f+8,yt+18,b.width-112.f,25,b.z+1},"",action(0),Role::textField,Material::neutral);
  edit_=control(s,{xt+b.width-52,yt+18,88,25,b.z+1},"Edit cell",action(1),Role::button,Material::neutral);
  up_=control(s,{xt+b.width-101,yt+b.height-16,65,24,b.z+1},"Up",action(2),Role::button,Material::neutral);
  down_=control(s,{xt+b.width-37,yt+b.height-16,58,24,b.z+1},"Down",action(3),Role::button,Material::neutral);
  status_=control(s,{xt+(b.width-145.f)*.5f+8,yt+b.height-16,b.width-145.f,24,b.z+1},"",action(4),Role::button,Material::outline);
  const float w=(b.width-16.f)/float(cols()),h=(b.height-92.f)/float(opts.visibleRows);
  for(unsigned c=0;c<cols();++c)
   headers_.push_back(control(s,{xt+8+w*(c+.5f),yt+45,w-3,23,b.z+1},"",action(5+c),Role::button,Material::outline));
  for(unsigned r=0;r<=opts.visibleRows;++r)for(unsigned c=0;c<cols();++c)
   cells_.push_back(control(s,{xt+8+w*(c+.5f),yt+59+h*(r+.5f),w-3,h-rowGap(h),b.z+1},"",action(5+unsigned(cols())+r*unsigned(cols())+c),Role::listItem,Material::neutral));
  if(opts_.elasticSpacing)neighbors_.tune(rowGap(h),.45);
  mapping_.resize(cells_.size());rebuild();scene=std::move(s);
 }
 View(const View&)=delete;View& operator=(const View&)=delete;
 View(View&&)=default;View& operator=(View&&)=default;
 [[nodiscard]] std::shared_ptr<Model> model()const{return model_;}
 [[nodiscard]] Mode mode()const noexcept{return opts_.mode;}
 [[nodiscard]] Position selected()const noexcept{return chosen_;}
 [[nodiscard]] std::size_t selectedColumn()const noexcept{return chosen_.column;}
 [[nodiscard]] std::size_t offset()const noexcept{return first_;}
 [[nodiscard]] double scrollPosition()const noexcept{return scroll_.position();}
 [[nodiscard]] std::size_t rowCount()const noexcept{return visible_.size();}
 [[nodiscard]] std::size_t cellPoolSize()const noexcept{return cells_.size();}
 [[nodiscard]] std::optional<VisibleRow> rowInSlot(unsigned slot)const{return at(slot);}
 [[nodiscard]] Id cellTensor(unsigned row,unsigned column)const{
  return row<=opts_.visibleRows&&column<cols()?cells_[row*cols()+column].id:0;
 }
 [[nodiscard]] Id jumpTensor()const noexcept{return status_.id;}
 [[nodiscard]] Id filterTensor()const noexcept{return filterBox_.id;}
 [[nodiscard]] Id editTensor()const noexcept{return edit_.id;}
 [[nodiscard]] Id scrollTensor(bool down)const noexcept{return down?down_.id:up_.id;}
 [[nodiscard]] Id headerTensor(unsigned col)const noexcept{return col<headers_.size()?headers_[col].id:0;}
 [[nodiscard]] std::string_view filterText()const noexcept{return filter_;}
 [[nodiscard]] bool isEditing()const noexcept{return editing_.has_value();}
 [[nodiscard]] bool owns(Id id)const noexcept{return id>=panel_.id&&id<=cells_.back().id;}
 void refresh(Window& w){
  const auto active=w.editing();
  if((editing_&&active==editing_->physical.id)||(filtering_&&active==filterBox_.id)||(jumping_&&active==status_.id))return;
  if(revision_!=model_->revision())rebuild();
  const auto b=opts_.bounds;const auto xt=b.x-b.width*.5f;
  const auto table=opts_.mode==Mode::table;
  const float width=(b.width-16.f)/float(table?cols():1);
  const auto current=w.editing();
  const auto clip=viewport();
  const float pitch=(b.height-92.f)/float(opts_.visibleRows);
  std::vector<Edit> patches;patches.reserve(cells_.size()+headers_.size()+6);
  auto patch=[&](Cell cell,bool active,Role role,std::optional<Material> style={},std::optional<float> x={},std::optional<float> size={},std::optional<float> y={}){
   auto e=w.authored(cell.id);
   set(e,field::opacity,shown_&&active?1.f:0.f);set(e,field::enabled,shown_&&active?1.f:0.f);
   set(e,field::role,float(role));
   if(style)set(e,field::material,float(*style));
   if(x)set(e,field::x,*x);if(size)set(e,field::width,*size);
   if(y){set(e,field::y,*y);clip.clip(e);}
   if(e.data()!=w.authored(cell.id).data())patches.push_back({cell.id,e});
  };
  patch(panel_,true,opts_.mode==Mode::tree?Role::tree:Role::list);
  patch(status_,true,Role::button);
  patch(filterBox_,true,Role::textField);patch(edit_,true,Role::button);
  patch(up_,scroll_.target()>0,Role::button);patch(down_,scroll_.target()<maxFirst(),Role::button);
  if(!shown_){if(!patches.empty())w.apply(patches);return;}
  if(current!=filterBox_.id)caption(w,filterBox_,filter_.empty()?std::string_view("Filter rows…"):std::string_view(filter_));
  caption(w,status_,visible_.empty()?"No matching rows":
      std::to_string(first_+1)+"–"+std::to_string(std::min(first_+opts_.visibleRows+(scroll_.fraction()>0?1:0),visible_.size()))+" / "+std::to_string(visible_.size())+"  |  Jump to row");
  for(unsigned c=0;c<cols();++c){
   auto& cell=headers_[c];patch(cell,table||c==0,Role::button,{},xt+8+width*(c+.5f),width-3);
   if(table||c==0){
    std::string status=sortColumn_==c?(ascending_?" ↑":" ↓"):"";
    caption(w,cell,prefix(model_->columns()[c].name,36)+status);
   }
  }
  const auto focus=w.focused();
  Position logicalFocus{};
  for(unsigned i=0;i<cells_.size();++i)if(cells_[i].id==focus){logicalFocus=mapping_[i];break;}
  Id newFocus=0;
  for(unsigned i=0;i<=opts_.visibleRows;++i){
   auto entry=at(i);
   const float y=clip.top+pitch*(i+.5f-scroll_.fraction())+neighbors_.offset(double(first_)+i);
   for(unsigned c=0;c<cols();++c){
    const auto cell=cells_[i*cols()+c];
    const bool shown=entry&&(table||c==0)&&y+(pitch-rowGap(pitch))*.5f>clip.top&&y-(pitch-rowGap(pitch))*.5f<clip.bottom;
    const auto indent=shown&&!table&&opts_.mode==Mode::tree?std::min(entry->depth,8u)*11.f:0.f;
    const auto position=shown?Position{entry->row,c}:Position{};
    mapping_[i*cols()+c]=position;
    const auto picked=shown&&chosen_==position;
    if(shown&&logicalFocus==position)newFocus=cell.id;
    patch(cell,shown,opts_.mode==Mode::tree?Role::treeItem:Role::listItem,picked?Material::accent:Material::neutral,
          xt+8+width*(c+.5f)+indent*.5f,width-3-indent,y);
    if(!shown||current==cell.id)continue;
    const auto& value=model_->find(entry->row)->cells[c];
    std::string marker;
    if(opts_.mode==Mode::tree&&!model_->children(entry->row).empty())
     marker=expanded_.contains(entry->row)||!filter_.empty()?"−  ":"+  ";
    // Keep full application values in the model; caption is only the visible cell preview.
    const float room=std::max(8.f,width-24.f-indent-float(marker.size())*4.f);
    caption(w,cell,marker+prefix(value,std::size_t(std::clamp(room/6.f,3.f,75.f))));
   }
  }
  if(!patches.empty())w.apply(patches);
  if(logicalFocus.row&&current==0&&newFocus!=focus)
   w.requestFocus(newFocus?newFocus:filterBox_.id);
  for(unsigned i=0;i<=opts_.visibleRows;++i){
   if(mapping_[i*cols()+chosen_.column]==chosen_&&chosen_.row&&(table||chosen_.column==0)){
    const auto cell=cellTensor(i,unsigned(chosen_.column));
    if(current==0&&w.selected()!=cell)w.select(cell);return;
   }
  }
  if(owns(w.selected())&&current==0)w.select(0);
 }
 // Invoked after the normal Window::frame()/native IME processing.
 void tick(Window& w){
  bool completed=(editing_&&w.editing()!=editing_->physical.id)||(filtering_&&w.editing()!=filterBox_.id)||(jumping_&&w.editing()!=status_.id);
  resolveEdit(w,false);if(completed||revision_!=model_->revision())refresh(w);
  if(!shown_||consumedFrame_==w.frameNumber())return;
  consumedFrame_=w.frameNumber();const auto input=w.lastInput();
  if(input.mouse==glass::Pointer::press){
   pressed_={};pressFrame_=consumedFrame_;auto hit=w.hovered();
   for(unsigned i=0;i<cells_.size();++i)if(cells_[i].id==hit){pressed_=mapping_[i];break;}
  }
  if(input.mouse==glass::Pointer::release){pressed_={};pressFrame_=0;}
  const auto clip=viewport();
  if(!w.editing()&&input.scrollY&&clip.contains(input.x,input.y)){
   const double pitch=(clip.bottom-clip.top)/opts_.visibleRows;
   scrollBy(w,-2.4*input.scrollY, std::floor(scroll_.position()+(input.y-clip.top)/pitch));
  }
  const auto last=scroll_.position();const auto reduced=w.reducedMotion();
  const bool moved=scroll_.advance(input.delta,reduced);
  const bool stretched=neighbors_.advance(scroll_.position()-last,input.delta,reduced);
  if(moved||stretched){first_=scroll_.first();refresh(w);}
 }
 void show(Window& w,bool show){
  resolveEdit(w,true);shown_=show;
  if(!show){
   std::vector<Edit> edits;
   for(Id id=panel_.id;id<=cells_.back().id;++id){auto e=w.authored(id);set(e,field::enabled,0);set(e,field::opacity,0);edits.push_back({id,e});}
   w.apply(edits);if(owns(w.selected()))w.select(0);
  }else refresh(w);
 }
 void scroll(Window& w,int rows){
  resolveEdit(w,true);if(revision_!=model_->revision())rebuild();
  snap(std::size_t(std::clamp(double(first_)+rows,0.,double(maxFirst()))));refresh(w);
 }
 void scrollTo(Window& w,std::size_t offset){
  resolveEdit(w,true);if(revision_!=model_->revision())rebuild();
  snap(std::min(offset,maxFirst()));refresh(w);
 }
 void scrollBy(Window& w,double rows,std::optional<double> anchor={}){
  resolveEdit(w,true);if(revision_!=model_->revision())rebuild();
  if(!std::isfinite(rows))return;
  const auto immediate=w.reducedMotion();
  const double prior=scroll_.target();
  scroll_.by(rows,immediate);
  if(opts_.elasticSpacing&&!immediate&&prior!=scroll_.target())
   neighbors_.engage(anchor.value_or(double(first_)+double(opts_.visibleRows/2)));
  if(immediate){neighbors_.reset();first_=scroll_.first();refresh(w);}
 }
 void filter(Window& w,std::string value){
  if(!validText(value))throw std::invalid_argument("Invalid data filter");
  resolveEdit(w,true);filter_=std::move(value);snap(0);rebuild();refresh(w);
 }
 void sort(Window& w,std::size_t column,bool ascending=true){
  if(column>=cols())throw std::out_of_range("Data view sort column");
  resolveEdit(w,true);sortColumn_=column;ascending_=ascending;snap(0);rebuild();refresh(w);
 }
 void setMode(Window& w,Mode mode){
  resolveEdit(w,true);opts_.mode=mode;if(mode!=Mode::table)chosen_.column=0;snap(0);rebuild();refresh(w);
 }
 bool expand(Window& w,RowId row,bool open){
  if(model_->children(row).empty())return false;
  resolveEdit(w,true);if(open)expanded_.insert(row);else expanded_.erase(row);
  rebuild();refresh(w);return true;
 }
 bool select(Window& w,Position target,bool reveal=true){
  if(!model_->find(target.row)||target.column>=cols()||(opts_.mode!=Mode::table&&target.column))return false;
  resolveEdit(w,true);if(revision_!=model_->revision())rebuild();
  chosen_=target;
  if(reveal){
   const auto found=std::find_if(visible_.begin(),visible_.end(),[&](const VisibleRow& row){return row.row==target.row;});
   if(found!=visible_.end()){
    const auto index=std::size_t(found-visible_.begin());
    const auto firstVisible=first_+(scroll_.fraction()>0?1:0);
    if(index<firstVisible)snap(index);else if(index-first_>=opts_.visibleRows)snap(index-opts_.visibleRows+1);
   }
  }
  refresh(w);return true;
 }
 bool beginEdit(Window& w){
  resolveEdit(w,true);
  const auto* row=model_->find(chosen_.row);
  if(!row||!model_->columns()[chosen_.column].editable||!shown_)return false;
  if(scroll_.moving()){scroll_.seek(scroll_.position(),true);first_=scroll_.first();}
  neighbors_.reset();refresh(w);
  for(unsigned i=0;i<=opts_.visibleRows;++i)if(mapping_[i*cols()+chosen_.column]==chosen_&&chosen_.row){
   const auto cell=cells_[i*cols()+chosen_.column];const auto& value=row->cells[chosen_.column];
   caption(w,cell,value);w.beginEdit(cell.id);editing_=EditingCell{chosen_,cell,value};return true;
  }
  return false;
 }
 bool handle(Window& w,Action a){
  if(!shown_||!a.code||!owns(a.tensor))return false;
  if(a.tensor==filterBox_.id){beginFilter(w);return true;}
  if(a.tensor==edit_.id){beginEdit(w);return true;}
  if(a.tensor==status_.id){resolveEdit(w,true);caption(w,status_,std::to_string(first_+1));w.beginEdit(status_.id);
   w.selectText(0,w.caption(status_.text).size());jumping_=true;return true;}
  if(a.tensor==up_.id||a.tensor==down_.id){scrollBy(w,a.tensor==up_.id?-1:1);return true;}
  for(unsigned c=0;c<headers_.size();++c)if(headers_[c].id==a.tensor){
   if(opts_.mode==Mode::table||c==0)sort(w,c,sortColumn_==c?!ascending_:true);return true;
  }
  for(unsigned i=0;i<cells_.size();++i)if(cells_[i].id==a.tensor){
   if(const auto position=mapping_[i];position.row&&model_->find(position.row)){
    if(w.lastInput().mouse==glass::Pointer::release&&pressFrame_&&pressFrame_<w.frameNumber()&&pressed_!=position)return true;
    const auto id=position.row;
    if(opts_.mode==Mode::tree&&!model_->children(id).empty()) { select(w,position,false);expand(w,id,!expanded_.contains(id)); }
    else if(chosen_==position)beginEdit(w);
    else select(w,position,false);
   }
   return true;
  }
  return false;
 }
};
} // namespace spatialui::tensor::data
