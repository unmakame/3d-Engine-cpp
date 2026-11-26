#pragma once
#include "mesh.hpp"
#include <SFML/Graphics/Color.hpp>

namespace models {
using sf::Color;
constexpr float pi = 3.14159265f;
struct Builder {
    Mesh mesh;
    std::vector<Color> colors;
    void face(Vec3 a, Vec3 b, Vec3 c, Color color, Vec3 outward) {
        if (dot(cross(b-a,c-a),outward)<0) std::swap(b,c);
        mesh.triangles.emplace_back(a,b,c);
        colors.push_back(color);
    }
    void tube(Vec3 a, Vec3 b, float radius, Color color,int sides=8) {
        Vec3 axis=(b-a).normalized();
        Vec3 u=cross(axis,std::abs(axis.y)<0.9f ? Vec3{0,1,0}:Vec3{1,0,0}).normalized();
        Vec3 v=cross(axis,u);
        auto rim=[&](int i){float t=2*pi*i/sides; return (u*std::cos(t)+v*std::sin(t))*radius;};
        for(int i=0;i<sides;++i){
            Vec3 r=rim(i),s=rim(i+1);
            face(a+r,a+s,b+r,color,r+s); face(a+s,b+s,b+r,color,r+s);
            face(a,a+s,a+r,color,-axis); face(b,b+r,b+s,color,axis);
        }
    }
    void ball(){
        const float g=(1+std::sqrt(5.f))/2;
        std::vector<Vec3> points;
        for(float a:{-1.f,1.f}) for(float b:{-g,g}){
            points.push_back({0,a,b}); points.push_back({a,b,0}); points.push_back({b,0,a});
        }
        auto edge=[&](int a,int b){return std::abs((points[a]-points[b]).length()-2)<0.01f;};
        auto cut=[&](int a,int b){return (points[a]*2+points[b]).normalized();};
        auto patch=[&](std::vector<Vec3> ring,Color color){
            Vec3 n{};
            for(auto p:ring)n+=p;
            n.normalize();
            Vec3 u=(ring[0]-n*dot(ring[0],n)).normalized(),v=cross(n,u);
            std::sort(ring.begin(),ring.end(),[&](Vec3 a,Vec3 b){return std::atan2(dot(a,v),dot(a,u))<std::atan2(dot(b,v),dot(b,u));});
            for(size_t i=0;i<ring.size();++i)face(n,ring[i],ring[(i+1)%ring.size()],color,n);
        };
        for(int i=0;i<12;++i){
            std::vector<Vec3> ring;
            for(int j=0;j<12;++j)if(edge(i,j))ring.push_back(cut(i,j));
            patch(ring,{42,45,52});
            for(int j=i+1;j<12;++j)for(int k=j+1;k<12;++k)
                if(edge(i,j)&&edge(i,k)&&edge(j,k))patch({cut(i,j),cut(j,i),cut(j,k),cut(k,j),cut(k,i),cut(i,k)},Color::White);
        }
    }
    void bike(){
        Color tire(40,42,48),metal(158,171,182),paint=Color::White;
        Vec3 rear{-1,0,0},front{1,0,0},crank{-.12f,-.08f,0},seat{-.43f,.89f,0},head{.65f,.78f,0};
        for(Vec3 hub:{front,rear})for(int i=0;i<28;++i){
            auto rim=[&](int j){float t=2*pi*j/28;return hub+Vec3{.62f*std::cos(t),.62f*std::sin(t),0};};
            tube(rim(i),rim(i+1),.041f,tire,6);
            if(i%2==0)tube(hub,rim(i),.009f,metal,4);
        }
        tube(rear,seat,.033f,paint); tube(rear,crank,.033f,paint); tube(crank,seat,.052f,paint);
        tube(seat,head,.052f,paint); tube(crank,head,.065f,paint); tube(head,front,.038f,paint);
        tube(seat,seat+Vec3{-.05f,.15f,0},.03f,metal);
        tube({-.67f,1.04f,0},{-.29f,1.04f,0},.053f,tire);
        Vec3 stem{.81f,.96f,0}; tube(head,stem,.033f,metal);
        tube(stem+Vec3{0,0,-.22f},stem+Vec3{0,0,.22f},.025f,tire);
        for(float sign:{-1.f,1.f}){
            Vec3 grip=stem+Vec3{0,0,.22f*sign},bend=grip+Vec3{.09f,-.08f,0};
            tube(grip,bend,.027f,tire);tube(bend,bend+Vec3{-.09f,-.11f,0},.027f,tire);
            Vec3 pedal=crank+Vec3{.14f*sign,-.11f*sign,.1f*sign};
            tube(crank,pedal,.022f,metal);tube(pedal,pedal+Vec3{0,0,.09f*sign},.03f,tire);
        }
    }
    void person(float phase,bool seated=false){
        Color shirt=Color::White,pants(56,68,90),skin(238,190,151);
        tube({0,.89f,0},{0,1.46f,seated?.23f:0.f},.23f,shirt);
        float lean=seated?.25f:0.f;
        tube({0,1.49f,lean},{0,1.81f,lean},.16f,skin,12);
        for(float side:{-1.f,1.f}){
            float swing=std::sin(phase)*side;
            Vec3 hip{side*.13f,.89f,0},knee{hip.x,.49f,.2f*swing},foot{hip.x,.08f,.34f*swing};
            if(seated){
                knee={hip.x,.64f,.35f+.07f*swing};
                foot={hip.x,.27f+.13f*std::cos(phase)*side,.19f+.14f*swing};
            }
            tube(hip,knee,.10f,pants);tube(knee,foot,.08f,pants);tube(foot,foot+Vec3{0,0,.14f},.07f,pants);
            Vec3 shoulder{side*.23f,1.39f,0},elbow{side*.31f,1.12f,-.13f*swing};
            if(seated){
                shoulder.z=.22f; elbow={side*.24f,1.18f,.49f};
                tube(shoulder,elbow,.08f,shirt);tube(elbow,{side*.22f,1.10f,.78f},.064f,skin);
                continue;
            }
            tube(shoulder,elbow,.08f,shirt);tube(elbow,elbow+Vec3{0,-.24f,-.1f*swing},.064f,skin);
        }
    }
};
}
