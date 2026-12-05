#include "SpatialUI/Tensor/Document.hpp"
#include "SpatialUI/Tensor/Recipes.hpp"
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

using namespace spatialui::tensor;
namespace G=spatialui::glass;
namespace R=spatialui::tensor::recipe;
static void check(bool c,const char* what){if(!c)throw std::runtime_error(what);}
static std::string read(const std::filesystem::path& p){
 std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};
}
int main(int argc,char** argv){
 try{
  bool validate=argc==2&&std::string_view(argv[1])=="--validate";
  if(argc>2||(argc==2&&!validate))throw std::invalid_argument("usage: SpatialDocumentTest [--validate]");
  Document d("Cafe\xCC\x81\r\nবাংলা\tالعربية\nשלום");
  auto before=std::string(d.text());
  check(before.find("\r")==std::string::npos&&before.find("    ")!=std::string::npos,"normalize multiline clipboard");
  auto split=d.text().find('\n');
  d.select(split,split);d.erase();
  check(d.text().starts_with("Caf\n"),"backspace removes one grapheme, not one byte/code point");
  check(d.undo()&&d.text()==before,"undo grapheme deletion");
  check(d.redo()&&d.text().starts_with("Caf\n"),"redo grapheme deletion");
  check(d.undo(),"undo again");
  bool invalid=false;
  try{d.select(4,4);}catch(const std::out_of_range&){invalid=true;}
  check(invalid,"cannot put cursor inside a combining grapheme");
  invalid=false;auto rev=d.revision();
  try{d.insert("\xFF");}catch(const std::invalid_argument&){invalid=true;}
  check(invalid&&rev==d.revision(),"malformed UTF-8 write must be atomic");
  d.select(0,split);d.toggle(TextStyle::bold);d.toggle(TextStyle::italic);d.toggle(TextStyle::underline);
  check(d.styles().size()==1&&d.styles()[0].style==(TextStyle::bold|TextStyle::italic|TextStyle::underline),"format per selected range");
  d.select(0,3);d.toggle(TextStyle::bold);
  check(d.styles().size()==2&&d.styles()[0].style==(TextStyle::italic|TextStyle::underline)&&d.styles()[1].begin==3,
        "partial range formatting splits style spans");
  check(d.undo()&&d.styles().size()==1,"format undo");
  d.select(split,split);d.insert("\n");
  check(!d.redo()&&d.text().substr(split,2)=="\n\n","new edit invalidates redo");
  d.select(0,d.text().size());d.erase();
  check(d.text().empty()&&d.styles().empty(),"delete multiline selection with styles");

  std::string sample="Bold italic and underlined. Wrap this line into several pieces.\n\nMixed বাংলা and العربية with שלום to compare.\n";
  for(int i=0;i<200;++i)sample+="Another full document line with fitting text on it.\n";
  Document body(sample);Scene s({3,true,{}});
  std::array<Id,5> slots{};
  for(unsigned i=0;i<slots.size();++i){
   auto e=R::textField(s,{435,220.f+float(i)*48.f,300,41,5},"",i+10);
   set(e,field::pinned,1);slots[i]=s.add(e);
  }
  const auto path=G::Runtime::executableDirectory(argv[0]);
  Window w({path,"Spatial Document Test","tensor",{},validate},std::move(s));w.fixedDelta(1.f/60.f);
  DocumentView edit(w,body,slots,295,18,4);
  auto total=edit.lineCount();
  check(total>200&&total<1000,"long document wraps into visual lines using four visible tensors plus overscan");
  bool hasBlank=false;
  for(auto l:edit.lines()){
   check(l.end>=l.begin&&l.end<=body.text().size(),"valid line byte bounds");
   check(body.text().substr(l.begin,l.end-l.begin).find('\n')==std::string::npos,"line caption excludes line separator");
   if(l.end==l.begin)hasBlank=true;
  }
  check(hasBlank,"preserve intentional blank lines");
  edit.scroll(130);check(edit.firstLine()==130,"virtual scrolling");edit.scroll(-400);check(edit.firstLine()==0,"clamp at top");
  w.setReducedMotion(false);
  w.frame(G::Input{-1,G::Pointer::move,432,260,.018f,-.5f});edit.tick();
  check(edit.scrollPosition()>0&&edit.scrollPosition()<1,"document smoothly scrolls on wheel");
  check(get(w.authored(slots[0]),field::y)<220,"document moves its actual line tensor");
  for(int j=0;j<16;++j){w.frame(G::Input{-1,G::Pointer::move,435,265,.04f});edit.tick();}
  check(edit.firstLine()==1,"document line recycling after animation");
  edit.scroll(-400);w.setReducedMotion(true);

  edit.setWidth(130);check(edit.lineCount()>total,"narrow width reflows document");
  edit.setWidth(295);check(edit.lineCount()==total,"restoring width restores wraps");
  auto t0=Text(get(w.authored(slots[0]),field::caption));
  check(w.caption(t0).starts_with("Bold italic"),"first recycled tensor bound to first wrapped line");
  auto temp=std::filesystem::temp_directory_path()/"spatial-document-test";
  struct Clean{std::filesystem::path d;~Clean(){std::error_code ec;std::filesystem::remove_all(d,ec);}} clean{temp};
  std::filesystem::create_directories(temp);
  for(int i=0;i<4;++i)w.frame();
  if(!w.frame({},temp/"plain.ppm"))throw std::runtime_error("capture plain failed");
  body.select(0,11);body.toggle(TextStyle::bold);body.toggle(TextStyle::underline);body.select(0,0);
  edit.refresh();
  if(!w.frame({},temp/"styled.ppm"))throw std::runtime_error("capture styled failed");
  auto plain=read(temp/"plain.ppm"),styled=read(temp/"styled.ppm");
  check(plain.size()>10000&&styled.size()==plain.size()&&plain!=styled,"formatted glyphs change rendered pixels");
  edit.focus();check(edit.focused(),"document acquires native text input");
  G::Input click;click.x=358;click.y=220;
  click.mouse=G::Pointer::press;w.frame(click);
  click.mouse=G::Pointer::release;w.frame(click);
  auto act=w.takeAction();check(act&&edit.handle(*act)&&body.caret()>0,"tensor pick places document cursor");
  body.select(body.text().size(),body.text().size());edit.refresh();
  check(edit.firstLine()>100,"caret movement brings end into viewport");
  check(w.authored(slots[3]).at(Row::material,1)>0,"final blank line remains interactive");
  edit.blur();check(!edit.focused(),"document releases native text input");
  check(w.validationErrors()==0,"Vulkan validation error");
  std::cout<<"PASS document: Unicode graphemes, formatting and undo/redo, wraps, virtual line recycling, GPU pixels and picking\n";
  return 0;
 }catch(const std::exception& e){std::cerr<<"SpatialDocumentTest: "<<e.what()<<'\n';return 1;}
}
