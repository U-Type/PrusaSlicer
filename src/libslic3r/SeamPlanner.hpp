// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "SeamMotion.hpp"
#include <sstream>
namespace Slic3r::SeamMotion {
using Ring=GCode::ExtrusionOrder::Perimeter;
using Batch=GCode::ExtrusionOrder::ExtruderExtrusions;
using GCode::SmoothPath;
inline XY xy(const Point& p){return {unscaled<double>(p.x()),unscaled<double>(p.y())};}
inline Point pt(XY a){return Point(scaled<coord_t>(a.x),scaled<coord_t>(a.y));}
inline XY start(const SmoothPath& r){return xy(r.front().path.front().point);}
inline XY finish(const SmoothPath& r){return xy(r.back().path.back().point);}
inline XY tangent(const SmoothPath& r,bool first){
    auto &p=first?r.front().path:r.back().path;
    XY d=first?xy(p[1].point)-xy(p[0].point):xy(p.back().point)-xy(p[p.size()-2].point);
    return d*(1/std::max(1e-8,len(d)));
}
inline bool simple(const SmoothPath& r){
    if(r.empty())return false;
    for(auto &e:r){
        if(e.path.size()<2 || e.path_attributes.role.is_bridge() ||
           !e.path_attributes.role.is_perimeter())return false;
        for(auto &p:e.path) if(p.radius!=0 || p.height_fraction!=1 || p.e_fraction!=1)return false;
    }
    return len(start(r)-finish(r))<.45;
}
inline bool plain(const std::string& script){
    std::istringstream stream(script);
    for(std::string s;std::getline(stream,s);){
        s=s.substr(0,s.find(';'));
        s.erase(std::remove_if(s.begin(),s.end(),[](char c){return c==' '||c=='\t'||c=='\r';}),s.end());
        if(!s.empty() && s!="G92E0.0" && s!="G92E0")return false;
    }
    return true;
}
inline bool plan(std::vector<Batch>& batches,const Layer& layer,const FullPrintConfig& cfg,
                 History& history,const std::optional<Point>& last,double height){
    const History old=history;
    history={};
    if(!cfg.sc_enabled.value || cfg.sc_percent.value<=0 || cfg.sc_limit.value<=0 ||
       batches.size()!=1 || cfg.nozzle_diameter.values.size()!=1 ||
       layer.lslices.size()!=1 || layer.lslices[0].holes.size()!=1 ||
       !layer.lower_layer || layer.lower_layer->lslices.size()!=1 ||
       layer.lower_layer->lslices.front().holes.size()!=1 ||
       cfg.spiral_vase.value || cfg.travel_ramping_lift.get_at(0) ||
       cfg.default_acceleration.value<=0)return false;
    auto &batch=batches.front();
    if(!batch.skirt.empty() || !batch.brim.empty() || batch.wipe_tower_start ||
       !batch.overriden_extrusions.empty() || batch.normal_extrusions.size()!=1)return false;
    auto &normal=batch.normal_extrusions.front();
    if(!normal.support_extrusions.empty() || normal.slices_extrusions.size()!=1)return false;
    auto &slice=normal.slices_extrusions.front();
    if(!slice.ironing_extrusions.empty() || slice.common_extrusions.size()!=1)return false;
    auto &island=slice.common_extrusions.front();
    if(!island.infill_ranges.empty() || island.perimeters.size()<2)return false;
    const auto &wall=layer.lslices.front(), &below=layer.lower_layer->lslices.front();
    const auto &outline=wall.contour.points;
    if(outline.empty())return false;
    XY lo=xy(outline.front()),hi=lo;
    for(auto &p:outline){
        XY q=xy(p);
        lo.x=std::min(lo.x,q.x);lo.y=std::min(lo.y,q.y);
        hi.x=std::max(hi.x,q.x);hi.y=std::max(hi.y,q.y);
    }
    XY center=(lo+hi)*.5;
    auto radius=[&](const Ring& r){return len(start(r.smooth_path)-center);};
    auto rings=island.perimeters;
    for(auto &r:rings){
        if(!r.extrusion_entity->is_loop() || r.wipe_offset || !simple(r.smooth_path))return false;
        double rad=radius(r);
        if(rad<4)return false;
        for(auto &e:r.smooth_path)for(auto &p:e.path)
            if(std::abs(len(xy(p.point)-center)-rad)>.12)return false;
    }
    const bool spiral=cfg.sc_mode.value==1;
    if(spiral || cfg.sc_alternate.value){
        bool outward=(layer.id()%2)==0;
        std::stable_sort(rings.begin(),rings.end(),[&](auto& a,auto& b){
            return outward?radius(a)<radius(b):radius(a)>radius(b);
        });
    }
    const double limit=std::min(cfg.sc_limit.value,double(cfg.retract_before_travel.get_at(0)));

    std::vector<Trace> pending;
    const char* reason="connector geometry";
    auto join=[&](SmoothPath* from,SmoothPath& to){
        reason="distance or retraction threshold";
        const double dz=from?0.:height;
        XY a=from?finish(*from):old.end,b=start(to);
        Trace t;
        t.original=len(b-a)+dz;
        t.layer=int(layer.id())+1;
        if(t.original>=cfg.retract_before_travel.get_at(0) || t.original>limit)return false;
        reason="curve or direction";
        const double trim=.5*fit_span(cfg.sc_span.value,t.original,limit);
        if(from && trim>0){
            GCode::clip_end(*from,scaled<double>(trim),scaled<double>(.002));
            GCode::reverse(to);
            GCode::clip_end(to,scaled<double>(trim),scaled<double>(.002));
            GCode::reverse(to);
            if(from->empty() || to.empty() || from->back().path.size()<2 || to.front().path.size()<2)return false;
            a=finish(*from);b=start(to);
        }
        // Wind into the next turn over its leading arc. Work on a copy
        // so that a failed Z join cannot leave the loop shortened.
        if(!from && spiral && trim>0){
            GCode::reverse(to);
            GCode::clip_end(to,scaled<double>(trim),scaled<double>(.002));
            GCode::reverse(to);
            if(to.empty() || to.front().path.size()<2)return false;
            b=start(to);
        }
        XY d=from?tangent(*from,false):old.dir,e=tangent(to,true);
        if(dot(d,e)<.85 || dot(b-a,d)<-.03)return false;
        // The connector inherits its flow from the first outgoing path.
        // Offset only the lower support mask, never the printable wall.
        t.width=to.front().path_attributes.width;
        t.allowance=cfg.sc_support_offset.get_abs_value(t.width);
        if(!(t.width>0 && t.allowance>=0 && t.allowance<=10.))return false;
        ExPolygons expanded;
        auto safe=[&](XY p,XY q){
            Line l(pt(p),pt(q));
            if(!wall.contains(l)){reason="current wall boundary";return false;}
            if(below.contains(l))return true;
            reason="previous layer support";
            if(t.allowance<=0)return false;
            // Do not bridge a notch between two supported endpoints.
            if(below.contains(pt(p)) && below.contains(pt(q)))return false;
            if(expanded.empty())
                expanded=offset_ex(below,scaled<float>(t.allowance),ClipperLib::jtRound);
            return expanded.size()==1 && expanded.front().holes.size()==1 &&
                   expanded.front().contains(l);
        };
        const double shoulder=trim>0 && (from || spiral)?.45:0.;
        reason="connector geometry or total length";
        if(!connect(t,a,b,d,e,center,dz,limit,cfg.sc_percent.value*.01,
                    cfg.sc_floor.value,spiral && (trim>0 || !from),shoulder,safe))return false;
        auto bridge=to.front();
        bridge.seam_transfer=true;
        bridge.path.clear();
        auto segment=to.front().path.front();
        for(size_t i=0;i<t.points.size();++i){
            auto &p=t.points[i];
            segment.point=pt(p.p);
            segment.height_fraction=dz>0?float(p.z/dz):1.f;
            segment.e_fraction=float(p.feed);
            if(i>0 && dz>0){
                double dx=len(p.p-t.points[i-1].p);
                segment.e_fraction*=float(std::hypot(dx,p.z-t.points[i-1].z)/dx);
            }
            bridge.path.push_back(segment);
        }
        to.insert(to.begin(),std::move(bridge));
        pending.push_back(std::move(t));
        return true;
    };
    // Transactional rollback if any connection within the group fails.
    for(size_t i=1;i<rings.size();++i){
        if(!join(&rings[i-1].smooth_path,rings[i].smooth_path)){
            history.skipped=reason;
            return false;
        }
    }
    if(cfg.sc_layers.value){
        if(old.layer!=layer.lower_layer || !old.layer)
            history.skipped="no eligible preceding layer";
        else if(!last || len(xy(*last)-old.end)>=.001)
            history.skipped="previous endpoint mismatch";
        else if(old.count!=rings.size())
            history.skipped="perimeter count changed";
        else if(cfg.retract_layer_change.get_at(0))
            history.skipped="layer retraction enabled";
        else if(!plain(cfg.before_layer_gcode.value) || !plain(cfg.layer_gcode.value))
            history.skipped="custom layer script";
        else if(!(height>.001 && std::abs(height-rings.front().smooth_path.front().path_attributes.height)<.001))
            history.skipped="layer height mismatch";
        else {
            auto next=rings.front().smooth_path;
            history.rises=join(nullptr,next);
            if(history.rises)rings.front().smooth_path.swap(next);
            else history.skipped=reason;
        }
    }
    history.layer=&layer;history.count=rings.size();
    history.end=finish(rings.back().smooth_path);
    history.dir=tangent(rings.back().smooth_path,false);
    // Keep any subsequent wipe on the final perimeter itself.
    for(auto& ring:rings)
        if(ring.smooth_path.front().seam_transfer)ring.wipe_offset=1;
    island.perimeters.swap(rings);
    for(auto &t:pending)record(std::move(t));
    return true;
}
}
