#include <SpatialUI/Core/ExecutablePath.hpp>
#include <SpatialUI/Animation/IllustratedFilm.hpp>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
using namespace spatialui::animation;

int main(int argc,char** argv) try {
    namespace fs=std::filesystem;
    const auto executable=spatialui::core::executableDirectory(argc?argv[0]:nullptr);
    IllustratedFilm film(800,640,45,executable/"pond-art.svg",[](Canvas& c,double t){
        constexpr auto L=Ease::linear;
        auto key=[&](std::initializer_list<Key> k){return sample(t,k);};
        const auto stride=key({{0,0},{3,0},{4,1},{11,1},{12,0},{32,0},{34,1},{41,1},{43,0}});
        const auto walk=cycle(t,1.7)*stride;
        const auto hop=key({{0,0},{24.7,0},{25.15,-17},{25.57,0},{26,-4},{26.4,0}});
        Pose body{key({{0,125},{3,125},{12,423,L},{31,423},{42,125,L},{45,125}}),
                  412+hop-6*std::abs(walk),key({{0,0},{12,0},{14,7},{22.5,5},{23,-14},{25,-6},{28,0}}),
                  t<32.5?1.0:-1.0,1};
        const auto lift=key({{0,0},{22.8,0},{24.2,1},{28.3,1},{31,0}});
        const auto cast=key({{0,0},{12,0},{13.4,-.35},{15,1},{21.9,1},{22.7,1.14},{24,.10},{25.1,.24},{30,.20},{31.9,0}});
        const auto bite=key({{0,0},{20.5,0},{21,1},{22.6,1},{24.7,0}});
        const auto arm=Pose{7,-40,-23-std::clamp(cast,-.4,1.)*47+4*walk};
        const auto hand=transform(body,transform(arm,{0,46}));
        const Point tip{hand.x+body.sx*(125*cast-115*(1-cast)+130*lift),hand.y-108-38*bite-65*lift};
        const auto splash=key({{0,0},{14.92,0},{15.14,1},{16.1,0},{20.5,0},{22.4,.78},{23,1},{24,0}});
        const Point floatAt{638+3*cycle(t,.57),471+2.5*cycle(t,1.4)+bite*6*cycle(t,3.1)};
        const auto fishX=key({{0,638},{22.8,638},{24.2,498},{25.2,512},{28.4,511},{31.4,371}});
        const auto fishY=key({{0,479},{22.8,479},{24.2,266},{25.2,315},{28.4,312},{31.4,473}});
        const auto clouds=[&](Canvas& p){
            p.layer({71+t*2.3,64,0,1.07,1.07,.91},[&](Canvas& a){a.art("cloud");});
            p.layer({535+t*.92,123,0,.76,.76,.86},[&](Canvas& a){a.art("cloud");});
        };
        c.art("scenery");
        clouds(c);
        for(int i=0;i<6;++i){
            const double x=556+39*i+12*cycle(t+i,.16), y=455+19*i;
            c.layer({x,y,0,1,1,.28+.12*cycle(t+i,.33)},[&](Canvas& a){a.oval({0,0},13+i*2,1.35,"#d4edd2");});
        }
        c.layer({661,526,0,1,1,.93},[&](Canvas& a){a.art("lily",2*cycle(t,.26),cycle(t,.65));});
        for(int i=0;i<10;++i){
            const double x=269+47*i+14*cycle(t+i,.18), y=268+13*(i%4)+13*cycle(t+i,.25);
            const double r=1.1+.24*(i%5);
            c.layer({x,y,0,1,1,.57+.28*cycle(t+i,.53)},[&](Canvas& a){a.oval({0,0},r,r,"#fff2a1");});
        }
        c.oval({body.x,477},48+2*stride,10,"#ab965e");
        const bool bucketDown=t>=12.5 && t<32.5;
        const Point bucketAt=bucketDown?Point{367,463}:transform(body,{-31-5*walk,18});
        c.layer({bucketAt.x,bucketAt.y,4*walk},[&](Canvas& a){
            if(t>=31.35) a.layer({3,-24,161,.56,.56},[&](Canvas& b){b.art("fish");});
            a.art("bucket");
        });
        const bool carrying=t<12.7||t>=31.9;
        const auto drawRod=[&]{
            c.cable(hand,{hand.x+body.sx*(18+48*cast),hand.y-40},{tip.x-25*cast,tip.y+bite*9},tip,"#443b30",6);
            c.cable(hand,{hand.x+body.sx*(18+48*cast),hand.y-40},{tip.x-25*cast,tip.y+bite*9},tip,"#b48253",2);
        };
        if(carrying) drawRod();
        c.layer(body,[&](Canvas& a){
            a.layer({17,-1,-17*walk+13*cast},[&](Canvas& b){b.art("leg");});
            a.layer({-13,-1,22*walk-10*cast},[&](Canvas& b){b.art("leg");});
            a.art("torso",0,-21);
            a.layer({-24,-36,-8+12*walk+21*cast},[&](Canvas& b){b.art("arm");});
            a.layer({3,-50,2.8*cycle(t,.7)+bite*8},[&](Canvas& b){
                b.art("head");
                const auto blink=std::fmod(t+.31,3.9);
                b.layer({0,0,0,1,blink<.08?.16:1},[&](Canvas& d){d.art("eyes");});
                if(t>=23 && t<32) b.path("M15 1 Q22 4 33-2 Q32 14 23 11Z","#a95544","#47392d",2);
                else b.path("M17 1 Q24 7 32 0","none","#45372c",2.4);
            });
            a.layer(arm,[&](Canvas& b){b.art("arm");});
        });
        if(!carrying) drawRod();
        if(t>=14.85 && t<23.3){
            c.cable(tip,{tip.x+14,tip.y+39},{floatAt.x-10,floatAt.y-12},floatAt,"#354f4b",1.8);
            c.art("float",floatAt.x,floatAt.y+2);
        }else if(t>=23.3 && t<31.35){
            c.cable(tip,{tip.x,tip.y+20},{fishX+3,fishY-11},{fishX,fishY},"#435950",1.6);
            c.layer({fishX,fishY,12*cycle(t,3.5)*key({{0,1},{26,1},{31,.25}})},[&](Canvas& a){a.art("fish");});
        }
        if(t>=14.85 && t<24) for(int i=0;i<3;++i){
            const double phase=std::fmod(t*.8+i/3.,1.), radius=8+phase*(22+26*splash);
            c.layer({floatAt.x,floatAt.y+2,0,1,1,(1-phase)*(.38+.49*splash)},[&](Canvas& a){a.oval({0,0},radius,radius*.26,"none","#cfede1",1.8);});
        }
        if(splash>.1)for(int i=0;i<9;++i){
            const auto angle=i*.33;
            const auto x=floatAt.x+(i-4)*12*splash;
            const auto y=floatAt.y-42*splash*std::sin(angle+.2);
            c.layer({x,y,21.*(i-4),1,1,splash},[&](Canvas& a){a.oval({0,0},1.6,4.6,"#def4dc");});
        }
        c.art("foreground");
        if(t<3.1){
            c.layer({405,103,0,1,1,key({{0,0},{.6,1},{2.4,1},{3.1,0}})},[&](Canvas& a){
                a.caption({0,0},"THE QUIET POND",32,"#2d514b");
                a.caption({0,26},"A SpatialUI illustrated short",13,"#3f6e60");
            });
        }
        if(t>=3.1 && t<7.3)c.bubble({202,228},"One fish. Then home.");
        if(t>=16 && t<19.9)c.bubble({453,209},"Come on, little pond.","I can wait.");
        if(t>=21.5 && t<23.5)c.bubble({409,192},"Oh! Something’s there.");
        if(t>=26 && t<30.2)c.bubble({328,174},"Look at those colors!",{},226);
        if(t>=36.6 && t<41.2)c.bubble({std::max(123.,body.x),212},"Made it before supper.");
        if(t>=43)c.layer({409,93,0,1,1,key({{42.8,0},{44.1,1}})},[&](Canvas& a){a.caption({0,0},"THE END",28,"#2d514b");});
    });
    return film.play(argc,argv,"The Quiet Pond | SpatialUI");
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
