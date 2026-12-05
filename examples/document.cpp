#include "SpatialUI/Tensor/Document.hpp"
#include "SpatialUI/Tensor/Recipes.hpp"
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace T=spatialui::tensor;
namespace R=T::recipe;
namespace G=spatialui::glass;
using namespace T;

namespace {
Id label(Scene& s,R::Bounds b,std::string_view text,float font,float tone=1){
 auto e=R::label(b,s.text(text),font,Align::left);
 set(e,field::pinned,1);set(e,field::opacity,tone);return s.add(e);
}
Id panel(Scene& s,R::Bounds b,float r=0,float g=0,float blue=0,float tint=0){
 auto e=R::panel(b,Material::opaque);set(e,field::pinned,1);set(e,field::radius,14);
 set(e,field::red,r);set(e,field::green,g);set(e,field::blue,blue);set(e,field::tint,tint);return s.add(e);
}
Id command(Scene& s,R::Bounds b,std::string_view t,unsigned code){
 auto e=R::button(b,s.text(t),code,Material::glass);
 set(e,field::pinned,1);set(e,field::retainFocus,1);set(e,field::fontSize,14);return s.add(e);
}
}

int main(int argc,char** argv){
 try{
  bool validation=false,trace=false,reduced=false;int frames=0;std::filesystem::path capture;
  for(int i=1;i<argc;++i){
   std::string a=argv[i];
   if(a=="--validate")validation=true;
   else if(a=="--frames"&&i+1<argc)frames=std::stoi(argv[++i]);
   else if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else if(a=="--trace")trace=true;
   else if(a=="--reduce-motion")reduced=true;
   else if(a=="--help"){
    std::cout<<"SpatialDocument [--validate] [--frames N --capture file.ppm]\n"
     <<"Click in the document to edit. Enter creates a new line. Scroll or Page Up/Down to browse.\n"
     <<"Ctrl+B/I/U/M styles, Ctrl+Z/Y undo/redo, Ctrl+A/C/X/V selection and clipboard.\n";
    return 0;
   }else throw std::invalid_argument("Unknown or incomplete option: "+a);
  }
  if(frames<0||(!capture.empty()&&!frames))throw std::invalid_argument("Capture requires --frames N");
  Scene s({3,reduced,{},false});
  panel(s,{430,363,765,586,0},.04f,.105f,.13f,.25f);
  label(s,{244,100,340,22,1},"SPATIALUI    /    TYPE STUDIO",12);
  label(s,{235,132,324,42,1},"The Field Journal",34);
  label(s,{596,130,418,29,1},"MULTILINE TENSOR DOCUMENT",13,.8f);
  panel(s,{439,402,684,408,3},.085f,.14f,.16f,.40f);
  label(s,{257,214,271,20,5},"01    /    WORKING DRAFT",11,.75f);
  const std::array<Id,9> constRows=[&]{
   std::array<Id,9> rows{};
   for(unsigned i=0;i<rows.size();++i){
    auto e=R::textField(s,{432,249.f+39.f*float(i),625,39,5},"",1000+i);
    set(e,field::material,float(Material::neutral));set(e,field::tint,0);
    set(e,field::pinned,1);set(e,field::radius,6);rows[i]=s.add(e);
   }
   return rows;
  }();
  command(s,{151,173,92,32,5},"Bold",1);command(s,{250,173,92,32,5},"Italic",2);
  command(s,{357,173,104,32,5},"Underline",3);command(s,{473,173,103,32,5},"Monospace",4);
  command(s,{626,173,77,32,5},"Undo",5);command(s,{711,173,77,32,5},"Redo",6);
  command(s,{712,619,75,31,5},"Narrow",7);command(s,{782,619,57,31,5},"Edit",8);
  auto stat=label(s,{362,619,512,25,5},"",13,.92f);Text token=0;
  label(s,{400,647,595,19,5},"Ctrl+B/I/U/M format   •   Ctrl+Z/Y undo/redo   •   Page keys or wheel to browse",12,.75f);
  Document doc("Observation I — The valley in low light\n"
               "Thin layers of rain move across the open ridge. The foreground is still sharp, but there is a second path behind it in the haze.\n"
               "\n"
               "বাংলা • العربية • שלום\n"
               "A single document can mix scripts, styles, and wrapping. Try selecting part of this paragraph, then choose Bold or Italic.\n"
               "\n"
               "Observation II — At the stone gate\n"
               "Three leaves catch in the glass. Beyond them, the roof almost disappears into a blue-gray sky.\n"
               "Notes: widen the frame, keep the fog, and move the light to the east.\n"
               "End of field entry.");
  auto emphasize=[&](std::string_view needle,TextStyle style){
   auto i=doc.text().find(needle);doc.select(i,i+needle.size());doc.toggle(style);
  };
  emphasize("Observation I",TextStyle::bold);emphasize("second path",TextStyle::italic);
  emphasize("mix scripts, styles, and wrapping",TextStyle::underline);
  emphasize("Observation II",TextStyle::bold);emphasize("Notes:",TextStyle::monospace);
  doc.select(0,0);
  Window w({G::Runtime::executableDirectory(argv[0]),"SpatialUI | Type Studio","tensor",{},validation,false},std::move(s));
  token=Text(get(w.authored(stat),field::caption));
  DocumentView view(w,doc,constRows,625,18,8);
  bool narrow=false;
  for(int n=0;!w.closed()&&(!frames||n<frames);){
   if(!w.frame({},n+1==frames?capture:std::filesystem::path{}))continue;
   ++n;
   if(auto a=w.takeAction()){
    if(!view.handle(*a)){
     if(a->code>=1&&a->code<=4){doc.toggle(TextStyle(1u<<(a->code-1)));view.focus();}
     else if(a->code==5)doc.undo();
     else if(a->code==6)doc.redo();
     else if(a->code==7){narrow=!narrow;view.setWidth(narrow?410:625);
      std::vector<Edit> changes;
      for(auto id:constRows){auto e=w.authored(id);set(e,field::x,119+get(e,field::width)*.5f);changes.push_back({id,e});}
      w.apply(changes);
     }else if(a->code==8)view.focus();
    }
   }
   view.tick();view.refresh();
   auto status=std::string(view.focused()?"Editing":"Ready")+
     "    |    Lines "+std::to_string(view.firstLine()+1)+"–"+
     std::to_string(std::min(view.firstLine()+constRows.size()-1,view.lineCount()))+
     " of "+std::to_string(view.lineCount())+
     "    |    "+std::to_string(doc.text().size())+" UTF-8 bytes";
   if(w.caption(token)!=status)w.setCaption(token,status);
  }
  if(trace)std::cout<<"settled-scroll="<<view.scrollPosition()<<" Document lines="<<view.lineCount()<<" style-runs="<<doc.styles().size()<<"\n"<<doc.text()<<'\n';
  if(w.validationErrors())throw std::runtime_error("Vulkan validation errors");
  return 0;
 }catch(const std::exception& e){std::cerr<<"SpatialDocument: "<<e.what()<<'\n';return 1;}
}
