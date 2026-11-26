#pragma once
#include "models.hpp"
#include <SFML/Graphics/Color.hpp>

enum class ModelKind { Cube, Pyramid, Teapot, Ball, Bike, Person, Shard };
struct Object {
    Mesh mesh;
    Vec3 position;
    bool playing = true;
    float speed = 1, amplitude = 0.65f, time = 0;
    bool spin = true;
    bool bounce = false;
    sf::Color tint{90,195,245};
    std::vector<sf::Color> parts;
    ModelKind kind = ModelKind::Cube;
    float facing = 0, scale = 1;
    bool posed = false, falling = false;
    Vec3 velocity;
    std::vector<models::Wheel> wheels,cranks;
    float wheelAngle=0,crankAngle=0;
    void roll(float distance){
        if(distance<=0)return;
        wheelAngle=std::fmod(wheelAngle-distance/(models::wheelRadius*scale),2*models::pi);
        crankAngle=std::fmod(crankAngle-distance/(1.8f*scale),2*models::pi);
        rotateParts(wheels,wheelAngle);
        rotateParts(cranks,crankAngle);
    }
    void rotateParts(const std::vector<models::Wheel>& parts,float angle){
        float c=std::cos(angle),s=std::sin(angle);
        auto rotate=[&](Vec3 p){return Vec3{p.x*c-p.y*s,p.x*s+p.y*c,p.z};};
        for(const auto& wheel:parts)for(size_t i=0;i<wheel.rest.size();++i){
            auto& tri=mesh.triangles[wheel.first+i];
            const auto& rest=wheel.rest[i];
            for(int j=0;j<3;++j)tri.p[j]=wheel.hub+rotate(rest.p[j]-wheel.hub);
            tri.normal=rotate(rest.normal);
        }
    }
    std::string name;
};

inline Object makeObject(ModelKind shape, Vec3 position) {
    Object obj;
    obj.position = position;
    obj.kind = shape;
    if(shape >= ModelKind::Ball){
        models::Builder builder;
        if(shape==ModelKind::Ball){builder.ball();obj.name="Football";obj.tint=sf::Color::White;}
        if(shape==ModelKind::Bike){builder.bike();obj.wheels=std::move(builder.wheels);obj.cranks=std::move(builder.cranks);obj.name="Colnago V1-rs";obj.tint=sf::Color::White;}
        if(shape==ModelKind::Person){builder.person(0);obj.name="Human";obj.spin=false;}
        obj.mesh=std::move(builder.mesh);obj.parts=std::move(builder.colors);
        return obj;
    }
    if (shape == ModelKind::Teapot && obj.mesh.loadFromFile("Engine/teapot.obj")) {
        obj.name = "Teapot";
    } else if (shape == ModelKind::Pyramid) {
        obj.name = "Pyramid";
        Vec3 a{-1,-1,-1}, b{1,-1,-1}, c{1,-1,1}, d{-1,-1,1}, top{0,1,0};
        obj.mesh.triangles = {{a,top,b}, {b,top,c}, {c,top,d}, {d,top,a}, {a,b,c}, {a,c,d}};
    } else {
        obj.name = "Cube";
        obj.mesh.defineCube();
    }
    // Fit imported and procedural geometry to the same editing scale.
    Vec3 low = obj.mesh.triangles.front().p[0], high = low;
    for (const auto& tri : obj.mesh.triangles) {
        for (const auto& p : tri.p) {
            low.x = std::min(low.x,p.x); high.x = std::max(high.x,p.x);
            low.y = std::min(low.y,p.y); high.y = std::max(high.y,p.y);
            low.z = std::min(low.z,p.z); high.z = std::max(high.z,p.z);
        }
    }
    const Vec3 center = (low + high) * 0.5f;
    const Vec3 size = high - low;
    float scale = 2.5f / std::max({size.x,size.y,size.z,0.001f});
    for (auto& tri : obj.mesh.triangles)
        for (auto& p : tri.p) p = (p - center) * scale;
    return obj;
}

