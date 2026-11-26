#pragma once
#include "mesh.hpp"
#include <SFML/Graphics/Color.hpp>

namespace models {
using sf::Color;
constexpr float pi = 3.14159265f;
constexpr float wheelRadius=.661f;
struct Wheel {
    Vec3 hub;
    size_t first;
    std::vector<Triangle> rest;
};
struct Builder {
    std::vector<Wheel> wheels;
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
        for(Vec3 hub:{front,rear}){
            size_t first=mesh.triangles.size();
            for(int i=0;i<28;++i){
            auto rim=[&](int j){float t=2*pi*j/28;return hub+Vec3{.62f*std::cos(t),.62f*std::sin(t),0};};
            tube(rim(i),rim(i+1),.041f,tire,6);
                if(i%2==0)tube(hub,rim(i),.009f,metal,4);
                if(i==3)tube(hub+(rim(i)-hub)*.59f,hub+(rim(i)-hub)*.82f,.022f,{255,175,63},6);
            }
            wheels.push_back({hub,first,{mesh.triangles.begin()+first,mesh.triangles.end()}});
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
    // Cross-sections along a bone. Each ring has independent width and depth.
    struct Ring { float along,width,depth; };
    void contour(Vec3 start,Vec3 end,std::initializer_list<Ring> rings,Color color,int sides=10){
        Vec3 axis=(end-start).normalized();
        Vec3 depth=cross({1,0,0},axis).normalized(),width=cross(axis,depth);
        auto vertex=[&](Ring ring,int i){
            float a=2*pi*i/sides;
            return start+(end-start)*ring.along+width*(ring.width*std::cos(a))+depth*(ring.depth*std::sin(a));
        };
        const Ring* first=rings.begin(),*last=rings.end()-1;
        for(int i=0;i<sides;++i){
            face(start,vertex(*first,i),vertex(*first,i+1),color,-axis);
            for(auto r=first;r<last;++r){
                Vec3 a=vertex(*r,i),b=vertex(*r,i+1),c=vertex(r[1],i),d=vertex(r[1],i+1);
                Vec3 outward=(a+b)*.5f-(start+(end-start)*r->along);
                face(a,b,c,color,outward);face(b,d,c,color,outward);
            }
            face(end,vertex(*last,i+1),vertex(*last,i),color,axis);
        }
    }
    void oval(Vec3 center,Vec3 radius,Color color,int sides=10){
        Vec3 h{0,radius.y,0};
        contour(center-h,center+h,{{0,radius.x*.13f,radius.z*.13f},{.18f,radius.x*.75f,radius.z*.75f},
                {.5f,radius.x,radius.z},{.82f,radius.x*.75f,radius.z*.75f},{1,radius.x*.13f,radius.z*.13f}},color,sides);
    }
    void person(float phase,bool seated=false){
        Color jersey=Color::White, denim(55,64,80),skin(220,166,130),hair(66,45,37),shoe(49,47,48);
        float lean=seated?.54f:0.f;
        Vec3 neck{0,1.48f,lean};
        contour({0,.89f,0},neck,{{0,.15f,.10f},{.20f,.16f,.115f},{.65f,.20f,.13f},
                {.87f,.212f,.11f},{1,.087f,.076f}},jersey,14);
        oval({0,.89f,0},{.17f,.14f,.12f},denim);
        tube(neck,neck+Vec3{0,.10f,0},.062f,skin);
        contour({0,1.55f,lean+.012f},{0,1.80f,lean},{{0,.053f,.067f},{.15f,.080f,.094f},
                {.42f,.10f,.11f},{.74f,.104f,.106f},{1,.071f,.076f}},skin,16);
        oval({0,1.765f,lean-.013f},{.108f,.066f,.111f},hair,16);
        oval({0,1.673f,lean+.112f},{.020f,.030f,.026f},skin);
        oval({0,1.624f,lean+.106f},{.032f,.007f,.008f},{147,89,79});
        for(float side:{-1.f,1.f}){
            oval({side*.103f,1.68f,lean-.002f},{.018f,.034f,.019f},skin);
            oval({side*.042f,1.698f,lean+.100f},{.019f,.009f,.009f},{53,45,40});
            oval({side*.042f,1.718f,lean+.099f},{.026f,.006f,.010f},hair);
            float swing=std::sin(phase)*side;
            Vec3 hip{side*.092f,.90f,0},knee{hip.x,.48f,.18f*swing},foot{hip.x,.085f,.32f*swing};
            foot.y+=.09f*std::max(0.f,-swing);
            if(seated){
                knee={hip.x,.62f,.35f+.09f*swing};
                foot={hip.x,.17f+.14f*std::cos(phase)*side,.26f+.14f*swing};
            }
            contour(hip,knee,{{0,.096f,.102f},{.3f,.103f,.111f},{1,.066f,.074f}},denim);
            contour(knee,foot,{{0,.067f,.070f},{.31f,.077f,.084f},{1,.046f,.049f}},denim);
            oval(foot+Vec3{0,-.022f,.049f},{.062f,.052f,.133f},shoe);
            oval(foot+Vec3{0,-.059f,.05f},{.063f,.018f,.132f},{180,177,165});
            Vec3 shoulder{side*.187f,1.392f,lean*.83f},elbow{side*.228f,1.12f,-.13f*swing};
            Vec3 hand=elbow+Vec3{0,-.238f,.04f-.13f*swing};
            if(seated){elbow={side*.24f,1.13f,.67f};hand={side*.22f,.90f,1.03f};}
            Vec3 cuff=shoulder+(elbow-shoulder)*.55f;
            contour(shoulder,cuff,{{0,.075f,.080f},{.45f,.080f,.083f},{1,.065f,.066f}},jersey);
            contour(cuff,elbow,{{0,.060f,.061f},{1,.047f,.049f}},skin);
            contour(elbow,hand,{{0,.047f,.047f},{.25f,.054f,.053f},{1,.032f,.033f}},skin);
            oval(hand,{.041f,.057f,.042f},skin);
        }
    }
};
}

