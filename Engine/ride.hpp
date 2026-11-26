#pragma once
#include "scene.hpp"
#include <limits>

struct Ride {
    static constexpr size_t none=std::numeric_limits<size_t>::max();
    size_t bike=none,hat=none;
    float speed=0,vertical=0;
    bool airborne=false;
    std::wstring status;
    size_t nearest(std::vector<Object>& scene,size_t walker,ModelKind kind){
        size_t best=none;
        float distance=std::numeric_limits<float>::max();
        for(size_t i=0;i<scene.size();++i){
            if(scene[i].kind!=kind || scene[i].falling) continue;
            float d=(scene[i].position-scene[walker].position).length();
            if(d<distance){distance=d;best=i;}
        }
        if(best==none){
            best=scene.size();
            scene.push_back(makeObject(kind,scene[walker].position));
        }
        return best;
    }
    static void pose(Object& person,bool seated){
        models::Builder model;
        model.person(person.time,seated);
        person.mesh=std::move(model.mesh);
        person.parts=std::move(model.colors);
    }
    static Vec3 forward(float facing){return {-std::sin(facing),0,std::cos(facing)};}
    void mount(std::vector<Object>& scene,size_t walker,float floor){
        if(airborne)return;
        auto position=scene[walker].position;
        if(bike==none){
            bike=nearest(scene,walker,ModelKind::Bike);
            auto& b=scene[bike];
            b.scale=models::ridingScale;scene[walker].time=b.crankAngle;
            b.posed=true;b.spin=b.bounce=false;
            scene[walker].facing=models::pi;
            b.position=position;b.position.y=floor+models::wheelRadius*b.scale;
            scene[walker].position.y=floor+(models::wheelRadius+models::Builder::saddle().y)*b.scale-.89f;
            status=L"W — разгон, S — тормоз";
        }else{
            if(speed>.2f){status=L"Для схода сначала остановитесь";return;}
            scene[walker].position+=cross(forward(scene[walker].facing),{0,1,0})*.8f;
            scene[walker].position.y=floor;
            bike=none;speed=0;status.clear();
        }
        pose(scene[walker],bike!=none);
    }
    void wear(std::vector<Object>& scene,size_t walker,float floor){
        if(hat!=none){
            scene[hat].position=scene[walker].position+Vec3{.8f,0,0};
            scene[hat].position.y=floor+.20f;hat=none;return;
        }
        hat=nearest(scene,walker,ModelKind::Teapot);
        auto& pot=scene[hat];
        pot.scale=.30f;pot.spin=pot.bounce=false;pot.posed=true;
    }
    void jump(){
        if(!airborne && bike==none){vertical=4.8f;airborne=true;}
    }
    void tick(std::vector<Object>& scene,size_t walker,float dt,float floor,float throttle,float turn,
              Vec3 footMotion,bool brake){
        auto& p=scene[walker];
        if(bike!=none){
            float previous=speed;
            speed=std::clamp(speed+dt*(brake?-12.f:throttle>0?3.5f:-.8f),0.f,7.f);
            p.facing-=turn*dt*1.8f*std::min(speed,1.f);
            Vec3 dir=forward(p.facing);
            Vec3 start=p.position;
            p.position+=dir*(speed*dt);
            p.position.x=std::clamp(p.position.x,-10.f,10.f);
            p.position.z=std::clamp(p.position.z,-10.f,10.f);
            auto& b=scene[bike];
            b.roll((p.position-start).length());
            b.position=p.position-dir*(models::Builder::saddle().x*b.scale);b.position.y=floor+models::wheelRadius*b.scale;
            b.facing=p.facing+models::pi/2;
            if(brake && previous>=3.f && hat!=none){
                auto& pot=scene[hat];
                pot.falling=true;pot.velocity=dir*previous+Vec3{0,.85f,0};
                hat=none;status=L"Чайник слетел!";
            }
            if(speed>0){p.time=b.crankAngle;pose(p,true);}
        }else{
            if(footMotion.length()>.01f){
                Vec3 dir=footMotion.normalized();p.position+=dir*(dt*2.4f);
                p.position.x=std::clamp(p.position.x,-11.5f,11.5f);
                p.position.z=std::clamp(p.position.z,-11.5f,11.5f);
                p.facing=std::atan2(-dir.x,dir.z);
                p.time+=dt*7;pose(p,false);
            }
            if(airborne){
                vertical-=9.81f*dt;p.position.y+=vertical*dt;
                if(p.position.y<=floor){p.position.y=floor;airborne=false;vertical=0;}
            }
        }
        if(hat!=none){
            auto& pot=scene[hat];pot.position=p.position+Vec3{0,1.99f,0};
            if(bike!=none)pot.position+=forward(p.facing)*.54f;
            pot.facing=p.facing;
        }
    }
};

// Each broken piece remains a scene object after the rider leaves the walk tab.
inline void advanceDebris(std::vector<Object>& scene,float dt,float floor){
    for(size_t i=0,count=scene.size();i<count;++i){
        auto& o=scene[i];
        if(!o.falling)continue;
        o.velocity.y-=9.81f*dt;o.position+=o.velocity*dt;o.facing+=dt*5;
        bool pot=o.kind==ModelKind::Teapot;
        if(o.position.y>floor+(pot?.19f:.035f))continue;
        o.falling=false;o.position.y=floor+.035f;
        if(!pot)continue;
        Vec3 hit=o.position;sf::Color tint=o.tint;
        for(int j=0;j<10;++j){
            float a=j*2.4f;
            Object piece;
            piece.name="Ceramic shard";piece.kind=ModelKind::Shard;
            piece.position=hit;piece.tint=tint;piece.posed=true;piece.spin=false;
            piece.mesh.triangles={{{-.09f,0,0},{.10f,0,.03f},{.025f,.055f,.09f}},
                                  {{.025f,.055f,.09f},{.10f,0,.03f},{-.09f,0,0}}};
            piece.facing=a;piece.falling=true;
            piece.velocity={std::cos(a)*(1+j*.11f),1+j%3*.4f,std::sin(a)*(1+j*.11f)};
            if(j==0)scene[i]=std::move(piece);else scene.push_back(std::move(piece));
        }
    }
}


