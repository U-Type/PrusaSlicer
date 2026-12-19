// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
#include <mutex>
#include <vector>
namespace Slic3r { class Layer; }
namespace Slic3r::SeamMotion {
struct XY { double x,y; };
inline XY operator+(XY a,XY b){return {a.x+b.x,a.y+b.y};}
inline XY operator-(XY a,XY b){return {a.x-b.x,a.y-b.y};}
inline XY operator*(XY a,double k){return {a.x*k,a.y*k};}
inline double len(XY a){return std::hypot(a.x,a.y);}
inline double dot(XY a,XY b){return a.x*b.x+a.y*b.y;}
// Leave room for the original gap, then check every generated chord separately.
inline double fit_span(double requested,double original,double limit){
    return std::min(requested,std::max(0.,limit-original-.005));
}
inline double ease(double t){return t*t*(3-2*t);}
struct History {
    const Layer* layer=nullptr;
    XY end{},dir{};
    size_t count=0;
    bool rises=false;
    const char* skipped=nullptr;
};
struct Sample { XY p; double z,feed; };
struct Trace {
    int layer=0;
    double length=0, original=0, width=0, allowance=0;
    std::vector<Sample> points;
};
inline std::mutex trace_mutex;
inline std::vector<Trace> traces;
inline void reset(){std::lock_guard<std::mutex> l(trace_mutex); traces.clear();}
inline void record(Trace t){
    std::lock_guard<std::mutex> l(trace_mutex);
    if(traces.size()<4096) traces.push_back(std::move(t));
}
// Normalized target. At the ends the original perimeter feed is retained.
// The center represents the originally dry transfer.
inline double feed(double t,double fraction,bool floor_only,double shoulder){
    double base=shoulder>0 ? 1-ease(std::min(1.,std::min(t,1-t)/shoulder)) : 0.;
    return floor_only ? std::max(base,fraction) : base+(1-base)*fraction;
}
// Construct an entire candidate before mutating either perimeter.
// Length includes every emitted chord and the vertical component.
template<class Accept>
bool connect(Trace& out,XY a,XY b,XY start_dir,XY end_dir,XY center,
             double dz,double limit,double fraction,bool floor_only,bool spiral,
             double shoulder,Accept inside){
    const double span=len(b-a);
    if(!(limit>0 && fraction>0 && fraction<=1 && span>.005 &&
         out.original<=limit && std::hypot(span,dz)<=limit))return false;
    const XY u=a-center,v=b-center;
    const double angle=std::atan2(u.x*v.y-u.y*v.x,dot(u,v));
    if(spiral && (std::abs(angle)>.4 || len(u)<1 || len(v)<1))return false;
    int count=std::clamp(int(std::ceil(std::hypot(span,dz)/.08)),3,256);
    Trace r=out; r.points={{a,0,1}}; r.length=0;
    for(int i=1;i<=count;i++){
        double t=double(i)/count,s=1-t;
        XY p;
        if(spiral){
            // A polar spiral with zero radial slope at each circular boundary.
            double theta=angle*t;
            XY rot{u.x*std::cos(theta)-u.y*std::sin(theta),
                   u.x*std::sin(theta)+u.y*std::cos(theta)};
            p=center+rot*(1+(len(v)/len(u)-1)*ease(t));
        }else if(shoulder>0){
            p=a*(s*s*(1+2*t))+b*(t*t*(1+2*s))+
              (start_dir*s-end_dir*t)*(span*s*t);
        }else p=a+(b-a)*t;
        if(i==count)p=b;
        double z=dz*(spiral?ease(t):t);
        const auto &prev=r.points.back();
        double xy=len(p-prev.p),d=std::hypot(xy,z-prev.z);
        if(xy<.002 || !inside(prev.p,p) || (r.length+=d)>limit)return false;
        double ratio=feed((i-.5)/count,fraction,floor_only,shoulder);
        r.points.push_back({p,z,ratio});
    }
    out=std::move(r);return true;
}
}
