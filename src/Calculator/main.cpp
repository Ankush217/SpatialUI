#include "SpatialUI/Glass/Runtime.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <array>
#include <iostream>
#include <string>
#include <vector>
namespace fs=std::filesystem;
using namespace spatialui::glass;
static int keyCode(int key,int mods){
 if(key>=GLFW_KEY_KP_0&&key<=GLFW_KEY_KP_9)key=GLFW_KEY_0+key-GLFW_KEY_KP_0;
 constexpr int digits[]={16,12,13,14,8,9,10,4,5,6};
 if(key>=GLFW_KEY_0&&key<=GLFW_KEY_9){
 if(mods&GLFW_MOD_SHIFT){if(key==GLFW_KEY_8)return 7;if(key==GLFW_KEY_5)return 2;return -1;}
 return digits[key-GLFW_KEY_0];}
 switch(key){
  case GLFW_KEY_KP_DIVIDE:case GLFW_KEY_SLASH:return 3;
  case GLFW_KEY_KP_MULTIPLY:return 7;
  case GLFW_KEY_KP_SUBTRACT:case GLFW_KEY_MINUS:return 11;
  case GLFW_KEY_KP_ADD:return 15;
  case GLFW_KEY_EQUAL:return (mods&GLFW_MOD_SHIFT)?15:19;
  case GLFW_KEY_KP_EQUAL:case GLFW_KEY_KP_ENTER:case GLFW_KEY_ENTER:return 19;
  case GLFW_KEY_KP_DECIMAL:case GLFW_KEY_PERIOD:return 18;
  case GLFW_KEY_BACKSPACE:return 24;
  case GLFW_KEY_DELETE:case GLFW_KEY_ESCAPE:case GLFW_KEY_C:return 0;
  case GLFW_KEY_N:return 1;
  case GLFW_KEY_T:return 25;
  case GLFW_KEY_M:return 26;
  default:return -1;
 }
}
static std::vector<Input> script(const std::string& str){
 std::vector<Input> out; for(char c:str){int k=-1;
 if(c>='0'&&c<='9')k=keyCode(GLFW_KEY_0+c-'0',0);
 else switch(c){case '+':k=15;break;case '-':k=11;break;case '*':k=7;break;case '/':k=3;break;case '=':k=19;break;case '.':k=18;break;case '%':k=2;break;case 'C':k=0;break;case 'N':k=1;break;case '<':k=24;break;case ' ':continue;default:throw std::runtime_error("Unknown script key");}
 out.push_back(Input{k});
 }return out;
}
int main(int argc,char** argv){
 try{
  bool test=false,validation=false,reduced=false;int frameLimit=0,theme=-1;std::string seq;fs::path capture;
  for(int i=1;i<argc;i++){
   std::string a=argv[i];
   if(a=="--validate")validation=true;else if(a=="--self-test")test=true;else if(a=="--reduce-motion")reduced=true;
   else if(a=="--frames"&&i+1<argc){frameLimit=std::stoi(argv[++i]);if(frameLimit<1)throw std::runtime_error("--frames must be positive");}
   else if(a=="--theme"&&i+1<argc){std::string th=argv[++i];if(th=="aurora")theme=0;else if(th=="tidal")theme=1;else if(th=="ember")theme=2;else if(th=="iris")theme=3;else throw std::runtime_error("No such theme");}
   else if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else if(a=="--script"&&i+1<argc)seq=argv[++i];
   else if(a=="--help"){std::cout<<"SpatialCalculator [--theme aurora|tidal|ember|iris] [--reduce-motion] [--validate] [--self-test]\nKeyboard: digits, + - * / %, Enter, Backspace, Escape/AC, N sign, T theme, M motion, Ctrl+Q.\n";return 0;}
   else throw std::runtime_error("Unknown or incomplete option: "+a);
  }

  {
   if(!capture.empty()&&(!frameLimit||test))throw std::runtime_error("--capture needs --frames N and cannot be used with --self-test");
   Runtime app({Runtime::executableDirectory(argv[0]),"SpatialUI | Liquid Calculator","calculator",keyCode,validation,true});
   auto run=[&](Input e){testing::step(app,e);};
   auto display=[&](){std::string value;auto p=app.state();for(int i=128;i<152&&p[i];i++)value.push_back(p[i]==127?'-':char(p[i]));return value;};
   if(theme>=0)run(Input{20+theme});
   if(reduced)run(Input{26});
   for(auto k:script(seq))run(k);
   if(test){
    const std::array<std::pair<const char*,const char*>,15> cases{{
     {"C12+3=","15"},{"C0.1+0.2=","0.3"},{"C8/0=","Error"},{"C9/4=","2.25"},
     {"C2+3===","11"},{"C9-14=","-5"},{"C3*1.2=","3.6"},{"C999999999*100=","9.99999999e+10"},
     {"C12<3","13"},{"C10N-2=","-12"},{"C200+10%=","220"},{"C200-10%=","180"},
     {"C1/1000000=","1e-6"},{"C1+2*3=","9"},{"C7.5.2","7.52"}
    }};
    int passed=0;for(auto input:cases){for(auto k:script(input.first))run(k);auto got=display();if(got!=input.second)throw std::runtime_error(std::string(input.first)+": expected "+input.second+", got "+got);++passed;}
    for(auto k:script("C"))run(k);
    testing::click(app,292,542);
    if(display()!="1")throw std::runtime_error("Pointer did not hit the 1 key");
    testing::click(app,602,126);
    if(app.state()[1]!=3)throw std::runtime_error("Pointer did not switch to Iris");
    const auto before=app.state()[59];
    run(Input{-1,Pointer::none,0,0,.1f});
    if(app.state()[59]==before)throw std::runtime_error("Liquid clock did not advance");
    run({26});
    if(app.state()[8]!=1u)throw std::runtime_error("Reduced motion did not toggle");
    const auto frozen=app.state()[59];
    run(Input{-1,Pointer::none,0,0,.1f});
    if(app.state()[59]!=frozen)throw std::runtime_error("Liquid clock moved in reduced motion");
    app.resize(640,670);run({});run({});
    if(display()!="1")throw std::runtime_error("Display state lost after resize");
    std::cout<<"PASS: "<<passed<<" GPU arithmetic cases plus pointer input, themes, reduced motion, and resize.\n";
   }else{
    for(int count=0;!app.closed()&&(!frameLimit||count<frameLimit);)if(app.frame({},count+1==frameLimit?capture:fs::path{}))++count;
    if(frameLimit)std::cout<<"GPU display: "<<display()<<"\n";
   }
   if(app.validationErrors())throw std::runtime_error("Vulkan validation reported "+std::to_string(app.validationErrors())+" error(s)");
  }
  return 0;
 }catch(const std::exception& ex){std::cerr<<"SpatialCalculator: "<<ex.what()<<"\n";return 1;}
}
