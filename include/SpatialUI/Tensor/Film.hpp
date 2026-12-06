#pragma once
#include "Motion.hpp"
#include <initializer_list>
#include <optional>
#include <string>

namespace spatialui::tensor::film {
struct PoseKey {float second,x,y;motion::Ease incoming=motion::Ease::smooth;};
// A film owns its authoring scene and can be replayed at arbitrary times.
class Film {
 struct Actor {Id id;Element base;std::optional<std::size_t> parent;};
 struct Channel {std::size_t actor;Field field;motion::Track track;};
 struct PointChannel {std::size_t actor;std::vector<PoseKey> keys;};
 struct Span {std::size_t actor;float from,to,fade;};
 struct Cue {float from,to,x,y;std::string speaker,first,second;bool right;};
 Scene scene_{{0,false,{},false}};
 std::vector<Actor> actors_;
 std::vector<Channel> channels_;
 std::vector<PointChannel> moves_;
 std::vector<Span> windows_;
 std::vector<Cue> cues_;
 float duration_;
 std::size_t check(Id id)const;
public:
 explicit Film(float duration);
 Scene& scene(){return scene_;}
 Id add(Element);
 Id box(recipe::Bounds,color::RGB,float radius=0);
 Id ellipse(recipe::Bounds,color::RGB);
 Id path(recipe::Bounds,vector::PathId,color::RGB);
 Id label(recipe::Bounds,std::string_view,float size,Align align=Align::center,color::RGB ink={.92f,.95f,1.f});
 Id segment(vector::Point from,vector::Point to,float z,float thickness,color::RGB);
 void attach(Id child,Id parent);
 void track(Id,Field,std::initializer_list<motion::Keyframe>);
 void move(Id,std::initializer_list<PoseKey>);
 void visible(Id,float from,float to,float fade=.45f);
 // The small bubble tail points toward the left/right speaker.
 void say(float from,float to,float x,float y,std::string_view speaker,
          std::string_view first,std::string_view second={},bool right=false);
 int run(int argc,char** argv,std::string_view title)&&;
};
}
