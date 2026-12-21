#pragma once
#include "drape.hpp"
#include "draw.hpp"
#include <cstring>
#include <stdexcept>

namespace atelier {
struct Wardrobe26 {
    struct Point {
        Vec3 bind;
        uint32_t color;
        float u,v,flex,blend;
        uint8_t group;
        uint16_t inside;
        int a,b;
    };
    struct Piece {
        std::vector<Point> points;
        std::vector<std::array<uint16_t,4>> quads;
    };
    std::array<Piece,5> clothes;
    std::vector<Vec3> pos,normal;
    Drape drape;

    static void weight(Point& v){
        auto p=v.bind;
        auto assign=[&](int a,int b,double mix){
            mix=std::clamp(mix,0.,1.);
            v.a=a;v.b=b;v.blend=float(mix*mix*(3.-2.*mix));
        };
        bool left=p.x>0;
        if(v.group==1||v.group==2){
            double t=((std::abs(p.x)-.099)*.30+(1.329-p.y)*.36)/.2196;
            left=v.group==2;
            if(t<.20)assign(6,left?80:125,(t+.055)/.23);
            else if(t<.8)assign(left?80:125,left?81:130,(t-.36)/.28);
            else assign(left?81:130,left?82:136,(t-.88)/.18);
        }else if(v.group==5){
            if(p.y<.84)assign(left?223:239,left?224:240,(.63-p.y)/.19);
            else assign(3,left?223:239,(1.008-p.y)/.167);
        }else if(v.group==3){
            assign(3,left?223:239,std::clamp(.30*std::min(1.,std::abs(p.x)/.10)*(1.03-p.y)/.28,0.,.267));
        }else if(p.y<1.064)assign(3,4,(p.y-.95)/.114);
        else if(p.y<1.175)assign(4,5,(p.y-1.064)/.111);
        else if(p.y<1.325)assign(5,6,(p.y-1.175)/.15);
        else assign(6,7,(p.y-1.33)/.075);
    }
    void load(const std::vector<uint8_t>& data){
        size_t i=0;
        auto get=[&]<class T>(T& x){
            if(data.size()-i<sizeof x)throw std::runtime_error("Short ST26");
            std::memcpy(&x,data.data()+i,sizeof x); i+=sizeof x;
        };
        uint32_t magic;get(magic);
        if(magic!=0x36325453)throw std::runtime_error("ST26 signature");
        for(auto& item:clothes){
            uint32_t nv,nq;get(nv);get(nq);
            if(nv>65535||nq>65535||nv==0||nq==0)throw std::runtime_error("ST26 size");
            item.points.resize(nv);item.quads.resize(nq);
            for(auto& v:item.points){
                float x,y,z;uint16_t u,w,pad;uint8_t f;
                get(x);get(y);get(z);get(u);get(w);get(v.color);get(v.group);get(f);get(pad);
                if(v.group>5||!(std::abs(x)+std::abs(y)+std::abs(z)<4.))throw std::runtime_error("ST26 point");
                if(pad>size_t(&v-item.points.data()))throw std::runtime_error("Invalid cloth order");
                v.inside=pad;
                v.bind={x,y,z};v.u=u/65535.f;v.v=w/65535.f;v.flex=f/255.f;weight(v);
            }
            for(auto& q:item.quads){
                get(q);for(auto j:q)if(j>=nv)throw std::runtime_error("ST26 face");
            }
        }
        if(i!=data.size())throw std::runtime_error("Extra ST26 bytes");
    }

    void sew(Draw& d,const EllenPose& pose,const std::array<Vec3,263>& rest,
             int style,double time,double wind,double water,double wet,int motion){
        const auto& piece=clothes.at(style);
        drape.update(pose,time,wind,water,wet,style);
        uint32_t start=uint32_t(d.samples.size());
        pos.resize(piece.points.size());normal.assign(pos.size(),Vec3{});
        for(size_t i=0;i<pos.size();++i){
            const auto& v=piece.points[i];
            auto map=[&](int j){return pose.position[j]+pose.rotation[j].apply(v.bind-rest[j]);};
            Vec3 p=map(v.a)*(1-v.blend)+map(v.b)*v.blend;
            pos[i]=motion||wind>.08||water>.01?drape.constrain(p,v.bind,v.group,v.flex):v.bind;
            // Unilateral inter-layer contact. Process the lining first,
            // then each overlapping wing, preserving the sewn direction.
            if(v.inside){
                const auto j=v.inside-1;
                Vec3 axis=normalized({v.bind.x,0,v.bind.z});
                double gap=dot(v.bind-piece.points[j].bind,axis);
                Vec3 n=pose.rotation[3].apply(axis);
                double required=std::clamp(gap*.42,0.,.006);
                pos[i]+=n*std::max(0.,required-dot(pos[i]-pos[j],n));
            }
        }
        for(auto [a,b,c,e]:piece.quads){
            Vec3 n=cross(pos[c]-pos[a],pos[e]-pos[b]);
            normal[a]+=n;normal[b]+=n;normal[c]+=n;normal[e]+=n;
            d.order.insert(d.order.end(),{start+a,start+b,start+c,start+c,start+e,start+a});
        }
        for(size_t i=0;i<pos.size();++i){
            const auto& v=piece.points[i];
            auto p=pos[i],n=normalized(normal[i]);
            uint32_t code=v.color==0xffdecf?28u:27u;
            d.samples.push_back({float(p.x),float(p.y),float(p.z),v.u,v.v,
                (code<<24)|(v.color&0xffffff),float(n.x),float(n.y),float(n.z),float(v.blend>.5?v.b:v.a)});
        }
    }
};
}
