#include <SpatialUI/Animation/IllustratedFilm.hpp>
#include <GLFW/glfw3.h>
// The Windows SDK's OpenGL 1.1 header does not declare this OpenGL 1.2 enum.
#ifndef GL_BGRA
#define GL_BGRA 0x80E1
#endif
#include <cairo.h>
#include <librsvg/rsvg.h>
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <memory>
#include <numbers>
#include <set>
#include <stdexcept>

namespace spatialui::animation {
namespace {
std::string xml(std::string_view s) {
    std::string out;
    for(char c:s) switch(c) {
        case '&':out+="&amp;";break; case '<':out+="&lt;";break;
        case '>':out+="&gt;";break; case '"':out+="&quot;";break;
        default:out+=c;
    }
    return out;
}
std::string xy(Point p){return number(p.x)+" "+number(p.y);}
unsigned pixels(int w,int h){
    if(w<1||h<1||w>4096||h>4096) throw std::runtime_error("invalid frame size");
    return unsigned(w)*unsigned(h);
}
}
std::string number(double v) {
    if(!std::isfinite(v)) throw std::runtime_error("nonfinite vector coordinate");
    std::array<char,340> b;
    const auto [end,err]=std::to_chars(b.data(),b.data()+b.size(),v,std::chars_format::fixed,3);
    if(err!=std::errc{}) throw std::runtime_error("invalid vector coordinate");
    auto k=end;
    while(k>b.data() && *(k-1)=='0') --k;
    if(k>b.data() && *(k-1)=='.') --k;
    return {b.data(),k};
}
double sample(double t,std::initializer_list<Key> keys) {
    if(!keys.size()) throw std::runtime_error("empty keyframe track");
    auto prev=keys.begin();
    if(t<=prev->time) return prev->value;
    for(auto next=prev+1;next!=keys.end();++next,++prev) if(t<next->time) {
        auto u=(t-prev->time)/(next->time-prev->time);
        if(next->incoming==Ease::hold) u=0;
        if(next->incoming==Ease::smooth) u=u*u*(3-2*u);
        return std::lerp(prev->value,next->value,u);
    }
    return prev->value;
}
double cycle(double t,double hz){return std::sin(2*std::numbers::pi*t*hz);}
Point transform(const Pose& p,Point b){
    const auto a=p.turn*std::numbers::pi/180;
    return {p.x+std::cos(a)*b.x*p.sx-std::sin(a)*b.y*p.sy,
            p.y+std::sin(a)*b.x*p.sx+std::cos(a)*b.y*p.sy};
}
void Canvas::layer(const Pose& p,const std::function<void(Canvas&)>& f) {
    body_+="<g opacity=\""+number(std::clamp(p.alpha,0.,1.))+"\" transform=\"translate("+xy({p.x,p.y})+") rotate("+number(p.turn)+") scale("+xy({p.sx,p.sy})+")\">";
    f(*this);
    body_+="</g>";
}
void Canvas::art(std::string_view id,double x,double y){
    body_+="<use xlink:href=\"#"+xml(id)+"\" x=\""+number(x)+"\" y=\""+number(y)+"\"/>";
}
void Canvas::path(std::string_view d,std::string_view fill,std::string_view ink,double width){
    body_+="<path d=\""+xml(d)+"\" fill=\""+xml(fill)+"\" stroke=\""+xml(ink)+"\" stroke-width=\""+number(width)+"\" stroke-linecap=\"round\" stroke-linejoin=\"round\"/>";
}
void Canvas::oval(Point p,double rx,double ry,std::string_view fill,std::string_view ink,double width){
    body_+="<ellipse cx=\""+number(p.x)+"\" cy=\""+number(p.y)+"\" rx=\""+number(rx)+"\" ry=\""+number(ry)+"\" fill=\""+xml(fill)+"\" stroke=\""+xml(ink)+"\" stroke-width=\""+number(width)+"\"/>";
}
void Canvas::cable(Point a,Point b,Point c,Point d,std::string_view ink,double width){
    path("M "+xy(a)+" C "+xy(b)+" "+xy(c)+" "+xy(d),"none",ink,width);
}
void Canvas::caption(Point p,std::string_view text,double size,std::string_view ink){
    body_+="<text x=\""+number(p.x)+"\" y=\""+number(p.y)+"\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\""+number(size)+"\" fill=\""+xml(ink)+"\">"+xml(text)+"</text>";
}
void Canvas::bubble(Point p,std::string_view first,std::string_view second,double w){
    layer({p.x,p.y},[&](Canvas& c){
        const auto x=number(-w/2), r=number(w/2); const int h=second.empty()?38:58;
        c.path("M "+x+" 12 Q "+x+" 0 "+number(-w/2+14)+" 0 H "+number(w/2-14)+" Q "+r+" 0 "+r+" 12 V "+number(h-12)+" Q "+r+" "+number(h)+" "+number(w/2-14)+" "+number(h)+" H 6 L -14 "+number(h+13)+" L -10 "+number(h)+" H "+number(-w/2+14)+" Q "+x+" "+number(h)+" "+x+" "+number(h-12)+" Z","#fff9e7","#263936",2);
        c.caption({0,25},first,16,"#233832");
        if(!second.empty()) c.caption({0,46},second,16,"#233832");
    });
}
IllustratedFilm::IllustratedFilm(int w,int h,double seconds,const std::filesystem::path& p,Direction dir)
    :w_(w),h_(h),duration_(seconds),direct_(std::move(dir)) {
    pixels(w,h);
    if(!std::isfinite(seconds)||seconds<=0||seconds>3600||!direct_) throw std::runtime_error("invalid film");
    std::ifstream in(p);
    if(!in) throw std::runtime_error("art file not found: "+p.string());
    symbols_={std::istreambuf_iterator<char>(in),{}};
}
std::string IllustratedFilm::svg(double t)const {
    Canvas c;
    direct_(c,std::clamp(t,0.,duration_));
    return "<svg xmlns=\"http://www.w3.org/2000/svg\" xmlns:xlink=\"http://www.w3.org/1999/xlink\" viewBox=\"0 0 "+std::to_string(w_)+" "+std::to_string(h_)+"\">"+symbols_+c.body()+"</svg>";
}
void IllustratedFilm::render(double t,int w,int h,unsigned char* data)const{
    auto markup=svg(t);
    GError* error=nullptr;
    auto fail=[&]{std::string msg=error?error->message:"vector rendering failed";if(error)g_error_free(error);return std::runtime_error(msg);};
    auto unref=[](RsvgHandle* p){g_object_unref(p);};
    std::unique_ptr<RsvgHandle,decltype(unref)> svgHandle(rsvg_handle_new_from_data(
        reinterpret_cast<const guint8*>(markup.data()),markup.size(),&error),unref);
    if(!svgHandle) throw fail();
    std::unique_ptr<cairo_surface_t,decltype(&cairo_surface_destroy)> surface(
        cairo_image_surface_create_for_data(data,CAIRO_FORMAT_RGB24,w,h,w*4),cairo_surface_destroy);
    std::unique_ptr<cairo_t,decltype(&cairo_destroy)> cr(cairo_create(surface.get()),cairo_destroy);
    cairo_set_source_rgb(cr.get(),.07,.10,.10);
    cairo_paint(cr.get());
    const RsvgRectangle viewport{0,0,double(w),double(h)};
    if(!rsvg_handle_render_document(svgHandle.get(),cr.get(),&viewport,&error)) throw fail();
    cairo_surface_flush(surface.get());
}
int IllustratedFilm::play(int argc,char** argv,const char* title)const try {
    int w=w_,h=h_,fps=24;
    double still=-1;
    std::filesystem::path out;
    bool verify=false, sequence=false;
    for(int i=1;i<argc;++i) {
        const std::string flag=argv[i];
        auto arg=[&]() -> const char* {if(++i>=argc)throw std::runtime_error("missing value for "+flag);return argv[i];};
        if(flag=="--still") {still=std::stod(arg());out=arg();}
        else if(flag=="--size"){w=std::stoi(arg());h=std::stoi(arg());}
        else if(flag=="--fps")fps=std::stoi(arg());
        else if(flag=="--export-ppm")sequence=true;
        else if(flag=="--verify")verify=true;
        else throw std::runtime_error("unknown argument "+flag);
    }
    std::vector<unsigned char> frame(4*pixels(w,h));
    if(fps<1||fps>120) throw std::runtime_error("fps out of range");
    auto write=[&](std::ostream& stream) {
        std::vector<char> rgb(frame.size()/4*3);
        for(std::size_t i=0,j=0;i<frame.size();i+=4,j+=3) {
            std::uint32_t p;
            std::copy_n(frame.data()+i,4,reinterpret_cast<unsigned char*>(&p));
            for(int c=0;c<3;++c) rgb[j+c]=char((p>>(16-8*c))&255);
        }
        stream<<"P6\n"<<w<<" "<<h<<"\n255\n";
        stream.write(rgb.data(),static_cast<std::streamsize>(rgb.size()));
        if(!stream) throw std::runtime_error("cannot write frame");
    };
    if(verify) {
        if(sample(1,{{0,0},{2,10,Ease::linear}})!=5 || std::abs(transform({3,8,90},{2,0}).y-10)>.001) throw std::runtime_error("transform or keyframe failed");
        std::set<std::uint64_t> signatures;
        for(int i=0;i<=12;++i){
            render(duration_*i/12,w,h,frame.data());
            std::uint64_t hash=14695981039346656037ull;
            for(auto c:frame) hash=(hash^c)*1099511628211ull;
            signatures.insert(hash);
            std::vector<unsigned char> repeat(frame.size());
            render(duration_*i/12,w,h,repeat.data());
            if(repeat!=frame) throw std::runtime_error("non-deterministic frame");
        }
        if(signatures.size()<6)throw std::runtime_error("too few distinct frames");
        std::cout<<"Verified "<<signatures.size()<<" distinct, deterministic illustrated frames across "<<duration_<<" seconds\n";
        return 0;
    }
    if(!out.empty()){
        if(out.extension()==".svg"){std::ofstream f(out);f<<svg(still);if(!f)throw std::runtime_error("cannot write SVG");}
        else{render(still,w,h,frame.data());std::ofstream f(out,std::ios::binary);write(f);}
        return 0;
    }
    if(sequence){for(int i=0;i<std::ceil(duration_*fps);++i){render(double(i)/fps,w,h,frame.data());write(std::cout);}return 0;}
    if(!glfwInit())throw std::runtime_error("cannot open a graphical session; --export-ppm works headless");
    struct Session{~Session(){glfwTerminate();}} session;
    auto* window=glfwCreateWindow(w,h,title,nullptr,nullptr);
    if(!window)throw std::runtime_error("cannot create film window");
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    GLuint tex{};
    glGenTextures(1,&tex);
    glBindTexture(GL_TEXTURE_2D,tex);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_BGRA,GL_UNSIGNED_BYTE,nullptr);
    glEnable(GL_TEXTURE_2D);
    double t=0,last=glfwGetTime();
    int shown=-1;
    bool paused=false,space=false;
    while(!glfwWindowShouldClose(window)){
        const auto now=glfwGetTime();
        if(!paused)t=std::min(t+now-last,duration_);
        last=now;
        const bool pressed=glfwGetKey(window,GLFW_KEY_SPACE)==GLFW_PRESS;
        if(pressed&&!space)paused=!paused;
        space=pressed;
        if(glfwGetKey(window,GLFW_KEY_R)==GLFW_PRESS)t=0;
        if(glfwGetKey(window,GLFW_KEY_ESCAPE)==GLFW_PRESS)break;
        if(const int index=int(t*fps);index!=shown){
            render(double(index)/fps,w,h,frame.data());
            glTexSubImage2D(GL_TEXTURE_2D,0,0,0,w,h,GL_BGRA,GL_UNSIGNED_BYTE,frame.data());
            shown=index;
        }
        int sw,sh;
        glfwGetFramebufferSize(window,&sw,&sh);
        if(sw>0&&sh>0){
            const auto s=std::min(double(sw)/w,double(sh)/h);
            glViewport(int((sw-w*s)/2),int((sh-h*s)/2),int(w*s),int(h*s));
            glClearColor(.03f,.05f,.05f,1);
            glClear(GL_COLOR_BUFFER_BIT);
            glBegin(GL_QUADS);
            glTexCoord2f(0,0);glVertex2f(-1,1);glTexCoord2f(1,0);glVertex2f(1,1);
            glTexCoord2f(1,1);glVertex2f(1,-1);glTexCoord2f(0,1);glVertex2f(-1,-1);
            glEnd();
            glfwSwapBuffers(window);
        }
        glfwWaitEventsTimeout(1./fps);
    }
    glDeleteTextures(1,&tex);
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
