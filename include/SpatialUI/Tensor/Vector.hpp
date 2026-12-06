#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace spatialui::tensor::vector {
struct Point {float x=0,y=0;};
struct Segment {Point start,end;};
using PathId=uint32_t;
inline constexpr std::size_t maxSegments=40,maxPaths=12;
struct Path {
 std::vector<Segment> segments;
 bool filled=false;
 float stroke=0.025f; // half width as a fraction of the smaller half-extent
};
inline void validate(const Path& p){
 if(p.segments.empty()||p.segments.size()>maxSegments||!std::isfinite(p.stroke)||
    p.stroke<0||p.stroke>.35f||(!p.filled&&p.stroke==0))
  throw std::invalid_argument("Invalid vector path size or stroke");
 for(const auto& s:p.segments)for(Point q:{s.start,s.end})
  if(!std::isfinite(q.x)||!std::isfinite(q.y)||std::abs(q.x)>1||std::abs(q.y)>1)
   throw std::invalid_argument("Vector coordinates must be normalized to [-1,1]");
 if(p.filled){
  for(std::size_t i=0;i<p.segments.size();++i){
   auto a=p.segments[i].end,b=p.segments[(i+1)%p.segments.size()].start;
   if(a.x!=b.x||a.y!=b.y)throw std::invalid_argument("Fill needs one closed contour");
  }
 }
}
class Draw {
 Path path_;
 Point here_{},start_{};
 bool started_=false;
public:
 Draw& move(float x,float y){here_=start_={x,y};started_=true;return *this;}
 Draw& line(float x,float y){
  if(!started_)throw std::logic_error("Move before drawing");
  if(path_.segments.size()>=maxSegments)throw std::length_error("Vector path segment budget exceeded");
  Point next{x,y};path_.segments.push_back({here_,next});here_=next;return *this;
 }
 Draw& curve(Point a,Point b,Point end,unsigned segments=8){
  if(!started_||segments<1||segments>maxSegments-path_.segments.size())
   throw std::invalid_argument("Invalid curve or segment count");
  const Point from=here_;
  for(unsigned n=1;n<=segments;++n){
   const float t=float(n)/float(segments),u=1.f-t;
   line(u*u*u*from.x+3*u*u*t*a.x+3*u*t*t*b.x+t*t*t*end.x,
        u*u*u*from.y+3*u*u*t*a.y+3*u*t*t*b.y+t*t*t*end.y);
  }
  return *this;
 }
 Draw& close(){return line(start_.x,start_.y);}
 [[nodiscard]] Path stroke(float radius=.025f)const{
  auto p=path_;p.stroke=radius;validate(p);return p;
 }
 [[nodiscard]] Path fill(float rim=0)const{
  auto p=path_;p.filled=true;p.stroke=rim;validate(p);return p;
 }
};
struct Pair {Path from,to;};
}
