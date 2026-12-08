#include "SpatialUI/Tensor/Document.hpp"
#include "SpatialUI/Tensor/Scroll.hpp"
#include "Ime.hpp"
#include "TextEngine.hpp"
#include <glib.h>
#include <algorithm>
#include <cmath>
#include <deque>
#include <limits>
#include <stdexcept>

namespace spatialui::tensor {
namespace {
std::string normalized(std::string_view s){
 if(s.size()>Document::maxBytes)throw std::length_error("Document exceeds 1 MiB");
 if(!s.empty()&&!g_utf8_validate(s.data(),gssize(s.size()),nullptr))
  throw std::invalid_argument("Invalid UTF-8 document");
 std::string out;out.reserve(s.size());
 for(std::size_t i=0;i<s.size();){
  auto c=static_cast<unsigned char>(s[i]);
  if(c=='\r'){out+='\n';++i;if(i<s.size()&&s[i]=='\n')++i;}
  else if(c=='\t'){out+="    ";++i;}
  else if(c=='\n'){out+='\n';++i;}
  else if(c<32||c==127)throw std::invalid_argument("Unexpected control in document");
  else{
   const auto n=c<128?1:c<224?2:c<240?3:4;
   if(g_utf8_get_char(s.data()+i)==0x2028||g_utf8_get_char(s.data()+i)==0x2029)out+='\n';
   else out.append(s.data()+i,n);
   i+=n;
  }
 }
 if(out.size()>Document::maxBytes)throw std::length_error("Document exceeds 1 MiB");
 return out;
}
void appendRun(std::vector<StyledRange>& out,std::size_t a,std::size_t b,TextStyle flags){
 if(a>=b||flags==TextStyle::plain)return;
 if(!out.empty()&&out.back().end==a&&out.back().style==flags)out.back().end=b;
 else out.push_back({a,b,flags});
}
std::vector<StyledRange> subRuns(std::span<const StyledRange> ranges,std::size_t lo,std::size_t hi){
 std::vector<StyledRange> out;
 auto it=std::lower_bound(ranges.begin(),ranges.end(),lo,[](auto r,std::size_t p){return r.end<=p;});
 for(;it!=ranges.end()&&it->begin<hi;++it)
  appendRun(out,std::max(lo,it->begin)-lo,std::min(hi,it->end)-lo,it->style);
 return out;
}
}
struct Document::Impl {
 struct State{
  std::string str;
  std::vector<StyledRange> spans;
  std::size_t caret=0,anchor=0;
  TextStyle active=TextStyle::plain;
  std::size_t bytes()const{return str.size()+spans.size()*sizeof(StyledRange);}
 };
 State now;
 std::vector<std::size_t> bounds{0};
 std::deque<State> past,future;
 uint64_t revision=0;
 void push(std::deque<State>& history){
  history.push_back(now);
  std::size_t size=0,keep=0;
  for(auto it=history.rbegin();it!=history.rend();++it){
   size+=it->bytes();
   if(keep&&size>16u<<20)break;
   if(++keep>=maxUndo)break;
  }
  while(history.size()>keep)history.pop_front();
 }
 void checkpoint(){push(past);future.clear();}
 void update(){bounds=documentGraphemes(now.str);++revision;}
 TextStyle styleAt(std::size_t at)const{
  auto i=std::lower_bound(now.spans.begin(),now.spans.end(),at,[](auto r,std::size_t p){return r.end<=p;});
  return i!=now.spans.end()&&i->begin<=at?i->style:TextStyle::plain;
 }
 void replace(std::size_t a,std::size_t b,std::string_view value){
  if(a==b&&value.empty())return;
  if(now.str.size()-(b-a)+value.size()>maxBytes)throw std::length_error("Document exceeds 1 MiB");
  checkpoint();
  auto left=subRuns(now.spans,0,a);
  appendRun(left,a,a+value.size(),now.active);
  for(auto r:subRuns(now.spans,b,now.str.size()))
   appendRun(left,a+value.size()+r.begin,a+value.size()+r.end,r.style);
  now.str.replace(a,b-a,value);now.spans=std::move(left);update();
  auto i=std::lower_bound(bounds.begin(),bounds.end(),a+value.size());
  now.caret=now.anchor=*i;
 }
};
Document::Document(std::string_view initial):p_(std::make_unique<Impl>()){
 p_->now.str=normalized(initial);p_->update();
}
Document::~Document()=default;
std::string_view Document::text()const{return p_->now.str;}
std::span<const StyledRange> Document::styles()const{return p_->now.spans;}
std::span<const std::size_t> Document::boundaries()const{return p_->bounds;}
std::size_t Document::caret()const{return p_->now.caret;}
std::size_t Document::anchor()const{return p_->now.anchor;}
uint64_t Document::revision()const{return p_->revision;}
TextStyle Document::typingStyle()const{return p_->now.active;}
std::pair<std::size_t,std::size_t> Document::selection()const{return{std::min(caret(),anchor()),std::max(caret(),anchor())};}
std::string_view Document::selectedText()const{auto [a,b]=selection();return text().substr(a,b-a);}
void Document::select(std::size_t anchor,std::size_t caret){
 auto valid=[&](auto p){return std::binary_search(p_->bounds.begin(),p_->bounds.end(),p);};
 if(!valid(anchor)||!valid(caret))throw std::out_of_range("Selection must be at grapheme boundaries");
 p_->now.caret=caret;p_->now.anchor=anchor;
 p_->now.active=p_->styleAt(caret?caret-1:0);
}
void Document::insert(std::string_view utf8){auto [a,b]=selection();p_->replace(a,b,normalized(utf8));}
void Document::erase(bool backward){
 auto [a,b]=selection();
 if(a==b){
  auto it=std::lower_bound(p_->bounds.begin(),p_->bounds.end(),a);
  if(backward){if(it==p_->bounds.begin())return;a=*std::prev(it);}
  else {if(std::next(it)==p_->bounds.end())return;b=*std::next(it);}
 }
 p_->replace(a,b,{});
}
void Document::move(int direction,bool extend){
 if(!direction)return;
 auto [a,b]=selection();
 std::size_t at=caret();
 if(!extend&&a!=b)at=direction<0?a:b;
 else{
  auto it=std::lower_bound(p_->bounds.begin(),p_->bounds.end(),at);
  if(direction<0&&it!=p_->bounds.begin())at=*std::prev(it);
  if(direction>0&&std::next(it)!=p_->bounds.end())at=*std::next(it);
 }
 select(extend?anchor():at,at);
}
void Document::toggle(TextStyle style){
 const auto bit=unsigned(style);
 if(!bit||bit>8||(bit&(bit-1)))throw std::invalid_argument("Toggle requires one rich text style");
 auto [a,b]=selection();
 if(a==b){p_->now.active=TextStyle(unsigned(p_->now.active)^bit);return;}
 auto mid=subRuns(p_->now.spans,a,b);
 std::size_t covered=0;
 for(auto r:mid)if(unsigned(r.style)&bit)covered+=r.end-r.begin;
 const bool add=covered!=b-a;
 p_->checkpoint();
 auto next=subRuns(p_->now.spans,0,a);
 std::size_t at=0;
 for(auto r:mid){
  if(add)appendRun(next,a+at,a+r.begin,style);
  appendRun(next,a+r.begin,a+r.end,TextStyle(add?(unsigned(r.style)|bit):(unsigned(r.style)&~bit)));
  at=r.end;
 }
 if(add)appendRun(next,a+at,b,style);
 for(auto r:subRuns(p_->now.spans,b,text().size()))appendRun(next,b+r.begin,b+r.end,r.style);
 p_->now.spans=std::move(next);p_->now.active=TextStyle(unsigned(p_->now.active)^bit);++p_->revision;
}
bool Document::undo(){
 if(p_->past.empty())return false;
 p_->push(p_->future);p_->now=std::move(p_->past.back());p_->past.pop_back();p_->update();return true;
}
bool Document::redo(){
 if(p_->future.empty())return false;
 p_->push(p_->past);p_->now=std::move(p_->future.back());p_->future.pop_back();p_->update();return true;
}

struct DocumentView::Impl {
 Window& w;Document& doc;
 std::vector<Id> slots;
 std::vector<Text> assets;
 std::vector<DocumentLine> layout;
 std::vector<Element> templateRows;
 std::size_t viewportLines=0;
 scroll::Axis scroll;
 uint64_t consumedFrame=0,pressFrame=0;
 std::optional<std::size_t> pressedLine;
 float pitch=0,top=0,bottom=0,previousFraction=-1;
 std::size_t first=0,prevFirst=std::numeric_limits<std::size_t>::max();
 std::size_t prevCaret=std::numeric_limits<std::size_t>::max(),prevAnchor=prevCaret;
 uint64_t rev=std::numeric_limits<uint64_t>::max();
 float width,font;
 std::optional<float> verticalX;
 std::optional<std::size_t> affinity;
 bool layoutDirty=true,visualDirty=true,ensureCaret=false;
 Id lastFocusedRow=0;
 std::optional<std::size_t> prevAffinity;
 std::string composition;
 Impl(Window& window,Document& d,std::span<const Id> rows,float widthPx,float fontPx,std::size_t visible)
  :w(window),doc(d),slots(rows.begin(),rows.end()),viewportLines(visible?visible:rows.size()),width(widthPx),font(fontPx){}
 bool overscan()const{return viewportLines<slots.size();}
 void jump(std::size_t line){scroll.limit(double(maxFirst()));scroll.seek(double(line),true);first=scroll.first();}

 std::size_t currentLine()const{
  if(affinity&&*affinity<layout.size()&&doc.caret()>=layout[*affinity].begin&&doc.caret()<=layout[*affinity].end)
   return *affinity;
  auto next=std::upper_bound(layout.begin(),layout.end(),doc.caret(),[](auto p,auto l){return p<l.begin;});
  return next==layout.begin()?0:std::size_t(std::prev(next)-layout.begin());
 }
 std::size_t maxFirst()const{return layout.size()>viewportLines?layout.size()-viewportLines:0;}
 std::string_view line(DocumentLine l)const{
  if(l.placeholder)return "…";
  return doc.text().substr(l.begin,l.end-l.begin);
 }
 std::vector<StyledRange> styles(DocumentLine l)const{
  return l.placeholder?std::vector<StyledRange>{}:subRuns(doc.styles(),l.begin,l.end);
 }
 void reflow(){
  if(!layoutDirty&&rev==doc.revision())return;
  layout=w.text_->wrap(doc.text(),doc.styles(),std::max(1.f,width-12.f)*44.f/font);
  scroll.limit(double(maxFirst()));first=scroll.first();rev=doc.revision();layoutDirty=false;visualDirty=true;affinity.reset();
 }
 void moveHorizontal(int direction,bool extend){
  reflow();
  if(!extend&&doc.anchor()!=doc.caret()){doc.move(direction);affinity.reset();return;}
  const auto at=currentLine();const auto row=layout[at];
  auto text=line(row);
  if(row.placeholder){doc.move(direction,extend);affinity.reset();return;}
  const auto offset=std::min(doc.caret()-row.begin,text.size());
  if(auto next=w.text_->visualStep(text,styles(row),offset,direction)){
   const auto p=row.begin+*next;
   doc.select(extend?doc.anchor():p,p);affinity=at;return;
  }
  if((direction<0&&at==0)||(direction>0&&at+1==layout.size()))return;
  const auto target=std::size_t(std::ptrdiff_t(at)+direction);
  const auto next=layout[target];const auto value=line(next);
  const auto local=next.placeholder?0:w.text_->indexAtX(value,styles(next),direction<0?100000.f:-100000.f);
  const auto p=next.begin+local;
  doc.select(extend?doc.anchor():p,p);affinity=target;
 }
 void moveVertical(int steps,bool extend){
  reflow();auto at=currentLine();auto row=layout.at(at);
  auto text=line(row);auto runs=styles(row);
  auto index=std::min(doc.caret()-row.begin,text.size());
  if(row.placeholder)index=0;
  if(!verticalX)verticalX=w.text_->caretX(text,runs,index);
  auto dest=std::size_t(std::clamp<std::ptrdiff_t>(std::ptrdiff_t(at)+steps,0,std::ptrdiff_t(layout.size()-1)));
  if(dest==at)return;
  row=layout[dest];text=line(row);runs=styles(row);
  index=row.placeholder?0:w.text_->indexAtX(text,runs,*verticalX);
  auto p=row.begin+index;
  doc.select(extend?doc.anchor():p,p);affinity=dest;
 }
};
DocumentView::DocumentView(Window& w,Document& doc,std::span<const Id> rows,float width,float font,std::size_t viewportLines)
 :p_(std::make_unique<Impl>(w,doc,rows,width,font,viewportLines)){
 if(rows.empty())throw std::invalid_argument("Document viewport needs at least one line tensor");
 if(viewportLines&&rows.size()!=viewportLines+1)
  throw std::invalid_argument("Animated document viewport needs exactly one extra line for overscan");

 if(!std::isfinite(width)||width<24||width>5000||!std::isfinite(font)||font<4||font>160)
  throw std::invalid_argument("Unsupported document viewport dimensions");
 for(auto id:rows){
  const auto& e=w.authored(id);
  const auto token=Text(get(e,field::caption));
  if(!token||!get(e,field::action)||std::count(rows.begin(),rows.end(),id)!=1||
     std::ranges::count_if(w.scene_.tensors_,[&](const Element& row){return Text(get(row,field::caption))==token;})!=1)
   throw std::invalid_argument("Document rows require unique IDs, captions and actions");
  p_->assets.push_back(token);p_->templateRows.push_back(e);
 }
 if(p_->overscan()){
  const float start=get(p_->templateRows.front(),field::y);
  const float pitch=get(p_->templateRows[1],field::y)-start;
  if(!(pitch>=4&&pitch<=500))throw std::invalid_argument("Animated document rows need positive uniform spacing");
  for(std::size_t i=0;i<rows.size();++i){
   const auto& e=p_->templateRows[i];
   if(get(e,field::pinned)!=1||get(e,field::parent)!=0||get(e,field::anchorY)!=0||
      get(e,field::offsetY)!=0||get(e,field::roll)!=0||get(e,field::pitch)!=0||get(e,field::yaw)!=0||
      std::abs(get(e,field::y)-(start+pitch*i))>.05f)
    throw std::invalid_argument("Animated document rows must be front-facing, pinned, and evenly spaced");
  }
  p_->pitch=pitch;p_->top=start-pitch*.5f;p_->bottom=p_->top+pitch*p_->viewportLines;
  scroll::Viewport{1,p_->top,2,p_->bottom}.validate();
 }

 refresh();
}
DocumentView::~DocumentView(){if(focused())try{blur();}catch(...){}}
void DocumentView::focus(){
 auto& v=*p_;auto& w=v.w;
 if(w.document_==this)return;
 if(w.document_)w.document_->blur();
 if(w.editing())w.finishEdit();
 w.document_=this;w.runtime_.setTextEntry(true);
 if(!w.ime_)w.ime_=std::make_unique<Ime>(w.runtime_);
 w.ime_->focus(true);
 v.ensureCaret=true;v.visualDirty=true;refresh();
}
void DocumentView::blur(){
 auto& v=*p_;auto& w=v.w;
 if(w.document_!=this)return;
 w.document_=nullptr;w.runtime_.setTextEntry(false);if(w.ime_)w.ime_->focus(false);
 v.composition.clear();v.visualDirty=true;v.lastFocusedRow=0;refresh();
}
bool DocumentView::ownsRow(Id id)const{return std::ranges::find(p_->slots,id)!=p_->slots.end();}
bool DocumentView::focused()const{return p_->w.document_==this;}
void DocumentView::setWidth(float width){
 if(!std::isfinite(width)||width<24||width>5000)throw std::invalid_argument("Unsupported document viewport width");
 if(p_->width==width)return;
 p_->width=width;p_->layoutDirty=true;p_->ensureCaret=focused();refresh();
}
void DocumentView::scroll(int delta){
 auto& v=*p_;v.reflow();
 v.jump(std::size_t(std::clamp<std::ptrdiff_t>(std::ptrdiff_t(v.first)+delta,0,std::ptrdiff_t(v.maxFirst()))));
 v.ensureCaret=false;refresh();
}
void DocumentView::scrollBy(double lines){
 auto& v=*p_;v.reflow();
 if(!std::isfinite(lines))return;
 v.ensureCaret=false;
 if(v.overscan()){
  const bool snap=v.w.reducedMotion();
  v.scroll.by(lines,snap);
  // Snap immediate moves to the nearest whole line only for the legacy
  // no-overscan constructor; smooth viewports can display fractional targets.
  if(snap){v.first=v.scroll.first();refresh();}
 }else scroll(int(std::lround(std::clamp(lines,-1000000.,1000000.))));
}
void DocumentView::tick(bool acceptWheel){
 auto& v=*p_;auto& w=v.w;
 if(v.consumedFrame==w.frameNumber())return;
 v.consumedFrame=w.frameNumber();
 const auto in=w.lastInput();
 if(in.mouse==glass::Pointer::press){
  v.pressFrame=v.consumedFrame;v.pressedLine.reset();const auto hit=w.hovered();
  if(auto i=std::ranges::find(v.slots,hit);i!=v.slots.end())v.pressedLine=v.first+std::size_t(i-v.slots.begin());
 }
 if(in.mouse==glass::Pointer::release){v.pressFrame=0;v.pressedLine.reset();}
 const auto& line=w.authored(v.slots.front());const auto x=get(line,field::x);
 const auto low=v.overscan()?v.top:get(v.templateRows.front(),field::y)-get(v.templateRows.front(),field::height)*.5f;
 const auto high=v.overscan()?v.bottom:get(v.templateRows.back(),field::y)+get(v.templateRows.back(),field::height)*.5f;
 if(acceptWheel&&in.scrollY&&in.y>=low&&in.y<high&&std::abs(in.x-x)<v.width*.5f)scrollBy(-2.25*in.scrollY);
 if(v.scroll.advance(in.delta,w.reducedMotion())){v.first=v.scroll.first();refresh();}
}
double DocumentView::scrollPosition()const noexcept{return p_->scroll.position();}
void DocumentView::refresh(){
 auto& v=*p_;auto& w=v.w;auto& d=v.doc;
 v.reflow();
 if(focused()&&(v.ensureCaret||v.prevCaret!=d.caret())){
  auto at=v.currentLine();
  if(at<v.first+(v.scroll.fraction()>0?1:0))v.jump(at);
  else if(at>=v.first+v.viewportLines)v.jump(at-v.viewportLines+1);
  else if(v.scroll.moving())v.scroll.seek(v.scroll.position(),true);
 }
 v.ensureCaret=false;
 const float fraction=v.scroll.fraction();
 const bool contentDirty=v.visualDirty||v.prevFirst!=v.first||v.prevCaret!=d.caret()||
                         v.prevAnchor!=d.anchor()||v.prevAffinity!=v.affinity;
 if(!contentDirty&&v.previousFraction==fraction)return;
 std::vector<Edit> changed;
 Id activeRow=0;
 for(std::size_t i=0;i<v.slots.size();i++){
  const auto id=v.slots[i];auto e=w.authored(id);
  const auto index=v.first+i;
  bool visible=index<v.layout.size();
  if(v.overscan()){
   float y=get(v.templateRows[i],field::y)-v.pitch*fraction;
   set(e,field::y,y);set(e,field::clipTop,v.top);set(e,field::clipBottom,v.bottom);
   const auto radius=get(e,field::height)*.5f;
   visible=visible&&y+radius>v.top&&y-radius<v.bottom;
  }
  set(e,field::width,v.width);set(e,field::fontSize,v.font);set(e,field::align,float(Align::left));
  for(auto f:{field::opacity,field::enabled,field::action})set(e,f,visible?get(v.templateRows[i],f):0);
  const bool newlyShown=visible&&!get(w.authored(id),field::enabled);
  if(e.data()!=w.authored(id).data())changed.push_back({id,e});
  if(!visible){if(!w.caption(v.assets[i]).empty())w.setDocumentLine(v.assets[i],{},{},-1,-1,-1,true);continue;}
  const auto row=v.layout[index];
  const auto [a,b]=d.selection();
  auto text=v.line(row);auto runs=v.styles(row);
  const bool overflow=row.placeholder;
  bool onCaret=focused()&&index==v.currentLine();
  if(onCaret)activeRow=id;
  if(!contentDirty&&!newlyShown)continue;
  int caret=onCaret?int(std::min(d.caret()-row.begin,text.size())):-1;
  if(overflow&&onCaret)caret=0;
  int anchor=caret,preeditEnd=-1;
  if(focused()&&!overflow&&a<b&&b>=row.begin&&a<=row.end){
   auto lo=int(std::clamp(a,row.begin,row.end)-row.begin);
   auto hi=int(std::clamp(b,row.begin,row.end)-row.begin);
   if(onCaret)anchor=d.caret()<d.anchor()?hi:lo;
   else {caret=hi;anchor=lo;}
  }
  std::string composed;
  if(onCaret&&!overflow&&!v.composition.empty()){
   auto start=std::min(caret,anchor),end=std::max(caret,anchor);
   composed=text;
   if(text.size()-std::size_t(end-start)+v.composition.size()<=Scene::maxTextBytes){
    composed.replace(std::size_t(start),std::size_t(end-start),v.composition);
    text=composed;preeditEnd=start+int(v.composition.size());caret=anchor=start;runs.clear();
   }
  }
  w.setDocumentLine(v.assets[i],text,runs,caret,anchor,preeditEnd,!onCaret);
 }
 w.apply(changed);
 if(activeRow&&activeRow!=v.lastFocusedRow)w.requestFocus(activeRow);
 v.lastFocusedRow=activeRow;v.prevAffinity=v.affinity;
 v.previousFraction=fraction;v.prevFirst=v.first;v.prevCaret=d.caret();v.prevAnchor=d.anchor();v.visualDirty=false;
}
bool DocumentView::handle(Action act,bool extend){
 auto& v=*p_;v.reflow();
 auto i=std::find(v.slots.begin(),v.slots.end(),act.tensor);
 if(i==v.slots.end())return false;
 auto lineIndex=v.first+std::size_t(i-v.slots.begin());
 if(lineIndex>=v.layout.size())return false;
 if(v.w.lastInput().mouse==glass::Pointer::release&&v.pressFrame&&v.pressFrame<v.w.frameNumber()&&v.pressedLine!=lineIndex)return true;
 auto row=v.layout[lineIndex];auto t=v.line(row);auto p=row.begin;
 if(!row.placeholder){
  // The fixed document viewport is intended for a front-facing pinned panel.
  auto bounds=v.w.solved(act.tensor);const auto input=v.w.lastInput();
  if(input.mouse==glass::Pointer::release||input.mouse==glass::Pointer::press){
   float x=(input.x-bounds.x+bounds.width*.5f-6.f)*44.f/v.font;
   p+=v.w.text_->indexAtX(t,v.styles(row),x);
  }
 }
 v.doc.select(extend?v.doc.anchor():p,p);v.affinity=lineIndex;v.verticalX.reset();v.composition.clear();
 if(focused()){v.ensureCaret=true;refresh();}else focus();
 return true;
}
std::size_t DocumentView::firstLine()const{return p_->first;}
std::size_t DocumentView::lineCount()const{return p_->layout.size();}
std::span<const DocumentLine> DocumentView::lines()const{return p_->layout;}
std::string_view DocumentView::preedit()const{return p_->composition;}
void DocumentView::input(unsigned code,std::string_view value,bool preedit){
 auto& v=*p_;auto& d=v.doc;auto& w=v.w;
 if(preedit){
  if(value.size()>Scene::maxTextBytes)return;
  validUtf8(value);v.composition=value;v.visualDirty=true;refresh();return;
 }
 if(code!=16&&code!=17&&code!=18&&code!=19&&code!=28&&code!=29)v.verticalX.reset();
 v.composition.clear();v.visualDirty=true;
 switch(code){
  case 0:if(!value.empty())d.insert(value);break;
  case 1:d.select(0,d.text().size());break;
  case 2:case 3:case 4:case 5:v.moveHorizontal(code==2||code==4?-1:1,code>=4);break;
  case 6:case 7:case 14:case 15:{
   v.reflow();auto line=v.currentLine();auto l=v.layout.at(line);auto p=code==6||code==14?l.begin:l.end;
   d.select(code>=14?d.anchor():p,p);v.affinity=line;break;
  }
  case 8:case 9:d.erase(code==8);break;
  case 10:d.insert("\n");break;
  case 11:case 12:if(!d.selectedText().empty()){w.runtime_.clipboard(d.selectedText());if(code==12)d.erase();}break;
  case 13:d.insert(w.runtime_.clipboard());break;
  case 16:case 17:case 18:case 19:v.moveVertical(code==16||code==18?-1:1,code>=18);break;
  case 20:d.undo();break;
  case 21:d.redo();break;
  case 22:d.toggle(TextStyle::bold);break;
  case 23:d.toggle(TextStyle::italic);break;
  case 24:d.toggle(TextStyle::underline);break;
  case 25:d.toggle(TextStyle::monospace);break;
  case 27:blur();return;
  case 28:case 29:v.moveVertical((code==28?-1:1)*int(v.viewportLines),false);break;
 }
 v.ensureCaret=true;refresh();
}

}
