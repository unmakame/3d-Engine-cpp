#pragma once
#include "mesh.hpp"
#include <SFML/Graphics/Color.hpp>

namespace models {
using sf::Color;
constexpr float pi = 3.14159265f;
constexpr float ridingScale=.63f;
constexpr float wheelRadius=.661f;
struct Wheel {
    Vec3 hub;
    size_t first;
    std::vector<Triangle> rest;
};
struct Builder {
    std::vector<Wheel> wheels, cranks;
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
    // An elliptical tube with flat side panels for paint and lettering.
    void aero(Vec3 a,Vec3 b,float halfHeight,float halfWidth,Color color){
        Vec3 direction=(b-a).normalized(), up{-direction.y,direction.x,0};
        Vec3 lateral{0,0,halfWidth};
        std::array<Vec3,8> ring;
        for(int i=0;i<8;++i){
            float t=(i+.5f)*pi/4;
            ring[i]=up*(halfHeight*std::sin(t))+lateral*std::cos(t);
        }
        for(int i=0;i<8;++i){
            Vec3 r=ring[i],s=ring[(i+1)%8],n=r+s;
            face(a+r,a+s,b+r,color,n);face(a+s,b+s,b+r,color,n);
            face(a,a+r,a+s,color,-direction);face(b,b+r,b+s,color,direction);
        }
    }
    void hoop(Vec3 hub,float outer,float inner,float thickness,Color color){
        constexpr int steps=48;
        for(int i=0;i<steps;++i){
            auto radial=[&](int n){float t=2*pi*n/steps;return Vec3{std::cos(t),std::sin(t),0};};
            Vec3 a=radial(i),b=radial(i+1),offset{0,0,thickness};
            for(float sign:{-1.f,1.f}){
                Vec3 center=hub+offset*sign;
                face(center+a*outer,center+b*outer,center+b*inner,color,offset*sign);
                face(center+a*outer,center+b*inner,center+a*inner,color,offset*sign);
            }
            for(float radius:{inner,outer}){
                Vec3 p=hub+a*radius,q=hub+b*radius,n=(a+b)*(radius==outer?1.f:-1.f);
                face(p-offset,q-offset,q+offset,color,n);face(p-offset,q+offset,p+offset,color,n);
            }
        }
    }
    void wheel(Vec3 hub){
        size_t first=mesh.triangles.size();
        hoop(hub,wheelRadius,.633f,.026f,{43,43,46});
        hoop(hub,.634f,.546f,.023f,{40,42,47});
        for(int i=0;i<24;++i){
            float t=2*pi*i/24;
            Vec3 radial{std::cos(t),std::sin(t),0};
            tube(hub+Vec3{0,0,i%2?.046f:-.046f},hub+radial*.55f,.0038f,{100,101,105},4);
        }
        for(float side:{-1.f,1.f})for(int group=0;group<3;++group)for(int stripe=0;stripe<3;++stripe){
            float t=2*pi*group/3+.080f*stripe;
            auto mark=[&](float angle,float r){return hub+Vec3{r*std::cos(angle),r*std::sin(angle),side*.024f};};
            Vec3 a=mark(t,.56f),b=mark(t+.049f,.56f),c=mark(t+.095f,.62f),d=mark(t+.046f,.62f);
            face(a,b,c,Color::White,{0,0,side});face(a,c,d,Color::White,{0,0,side});
        }
        Vec3 rotor=hub+Vec3{0,0,-.063f};
        hoop(rotor,.15f,.128f,.006f,{160,161,165});
        for(int i=0;i<6;++i){
            float t=i*pi/3;
            tube(rotor,rotor+Vec3{.14f*std::cos(t),.14f*std::sin(t),0},.009f,{138,138,142},4);
        }
        wheels.push_back({hub,first,{mesh.triangles.begin()+first,mesh.triangles.end()}});
    }
    void wordmark(Vec3 start,Vec3 end,float side){
        // Stroke paths on a 3 by 5 grid, ordered C O L N A G O.
        const char* letters[]={"2010000103131424","100001031424232110","000424","04002420","041024 031323","2010000103131424232212","100001031424232110"};
        Vec3 x=(end-start).normalized(),y{-x.y,x.x,0};
        float unit=(end-start).length()/21;
        if(side<0){start=end;x=-x;}
        for(int letter=0;letter<7;++letter){
            const char* path=letters[letter];
            Vec3 prev;bool pen=false;
            while(*path){
                if(*path==' '){++path;pen=false;continue;}
                float u=*path++-'0', v=4-(*path++-'0');
                Vec3 point=start+x*((3*letter+u+.12f*v)*unit)+y*((v-2)*.021f)+Vec3{0,0,side*.052f};
                if(pen && (point-prev).length()>.0001f)tube(prev,point,.0067f,{244,240,229},4);
                prev=point;pen=true;
            }
        }
    }
    // Section endpoints follow the two visible edges in the side photograph.
    struct ProfileSection { float x1,y1,x2,y2,depth; };
    static Vec3 sidePoint(float x,float y,float z=0){
        constexpr float scale=wheelRadius/113.f;
        float axleLine=253.f-(x-133.f)*4.f/323.f;
        return {(x-294.5f)*scale,(axleLine-y)*scale,z};
    }
    static Vec3 saddle(){return sidePoint(209,41);}
    static Vec3 hood(float side){return sidePoint(473,65,.20f*side);}
    static Vec3 pedal(float side,float angle){
        Vec3 center=sidePoint(272,279);
        return center+Vec3{.19f*std::cos(angle)*side,.19f*std::sin(angle)*side,.15f*side};
    }
    static Vec3 riderPoint(Vec3 point){
        Vec3 delta=(point-saddle())*ridingScale;
        return {-delta.z,.89f+delta.y,delta.x};
    }
    static Vec3 bentJoint(Vec3 root,Vec3 target,float length,Vec3 bend){
        Vec3 axis=target-root;
        float span=axis.length();
        axis=axis.normalized();
        Vec3 normal=(bend-axis*dot(bend,axis)).normalized();
        return (root+target)*.5f+normal*std::sqrt(std::max(0.f,length*length-span*span*.25f));
    }
    void profile(std::initializer_list<ProfileSection> sections,Color color,float offset=0){
        std::array<Vec3,8> previous{};
        Vec3 previousCenter;
        bool first=true;
        for(const auto& s:sections){
            Vec3 a=sidePoint(s.x1,s.y1,offset),b=sidePoint(s.x2,s.y2,offset);
            Vec3 center=(a+b)*.5f, radius=(a-b)*.5f, depth{0,0,s.depth};
            std::array<Vec3,8> ring;
            for(int k=0;k<8;++k){
                float t=k*pi/4;
                ring[k]=center+radius*std::cos(t)+depth*std::sin(t);
            }
            if(!first){
                for(int k=0;k<8;++k){
                    int j=(k+1)%8;
                    Vec3 outward=(ring[k]+ring[j])*.5f-center;
                    face(previous[k],previous[j],ring[j],color,outward);
                    face(previous[k],ring[j],ring[k],color,outward);
                }
            }

            if(first || &s==sections.end()-1){
                Vec3 axis=first?center-sidePoint((sections.begin()+1)->x1,(sections.begin()+1)->y1):center-previousCenter;
                for(int k=0;k<8;++k)face(center,ring[k],ring[(k+1)%8],color,axis);
            }
            previous=ring;previousCenter=center;first=false;
        }
    }
    void bike(){
        Color carbon(38,39,43),white=Color::White,red(216,36,43),metal(132,133,138);
        Vec3 rear=sidePoint(133,253),front=sidePoint(456,249),bb=sidePoint(272,279);
        wheel(front);wheel(rear);
        // Curved seat tube and rear-wheel cutout.
        profile({{224,101,245,103,.037f},{220,120,244,118,.041f},{204,149,229,150,.044f},
                 {214,161,236,161,.044f},{232,191,245,188,.044f},{241,219,252,217,.045f},
                 {245,244,261,242,.048f},{251,277,283,275,.055f}},carbon);
        profile({{206,48,217,47,.026f},{214,73,225,72,.030f},{224,102,238,104,.035f}},carbon);
        profile({{229,101,233,124,.037f},{252,100,253,110,.036f},{283,98,284,104,.035f}},carbon);
        profile({{283,98,284,104,.035f},{344,93,345,99,.038f},{373,91,375,103,.042f},
                 {390,87,399,112,.047f}},white);
        profile({{255,265,280,288,.052f},{294,231,310,252,.052f},{333,190,351,210,.052f},
                 {374,145,394,164,.052f}},carbon);
        profile({{374,145,394,164,.052f},{385,128,407,148,.054f},{384,103,408,126,.053f},
                 {379,92,399,87,.050f}},white);
        for(float side:{-1.f,1.f}){
            float rearOffset=side*.052f;
            profile({{130,248,134,259,.022f},{157,213,166,216,.019f},{202,148,212,155,.022f},
                     {223,113,236,116,.028f}},carbon,rearOffset);
            profile({{131,247,133,260,.023f},{162,247,163,265,.025f},{222,252,224,271,.027f},
                     {267,255,276,282,.035f}},carbon,rearOffset);
            float fork=side*.066f;
            profile({{397,131,417,125,.025f},{408,164,430,159,.026f}},white,fork);
            profile({{408,164,430,159,.026f},{431,222,447,216,.022f}},carbon,fork);
            profile({{431,222,447,216,.022f},{448,253,463,249,.019f}},red,fork);
            wordmark(sidePoint(311,231),sidePoint(378,154),side);
            // Seat rails beneath the tapered saddle.
            tube(sidePoint(186,44,side*.026f),sidePoint(207,53,side*.026f),.008f,metal);
            tube(sidePoint(207,53,side*.026f),sidePoint(236,42,side*.026f),.008f,metal);
        }
        profile({{169,35,170,37,.012f},{180,36,183,44,.065f},{200,38,202,48,.083f},
                 {217,38,219,44,.055f},{239,38,239,42,.021f},{248,39,248,41,.012f}},carbon);
        profile({{380,87,386,95,.033f},{405,70,409,78,.032f},{427,60,428,69,.031f}},carbon);
        Vec3 bar=sidePoint(428,64);
        tube(bar+Vec3{0,0,-.20f},bar+Vec3{0,0,.20f},.022f,carbon);
        for(float side:{-1.f,1.f}){
            float z=side*.20f;
            profile({{426,60,427,69,.022f},{447,61,447,71,.025f},{464,60,461,72,.026f},
                     {479,56,477,70,.027f},{484,50,491,55,.023f}},carbon,z);
            profile({{449,69,460,69,.023f},{452,78,464,78,.025f},{446,93,456,96,.025f},
                     {433,104,439,113,.025f},{418,109,420,119,.024f},{407,108,408,117,.022f}},carbon,z);
            profile({{476,65,486,65,.020f},{476,84,483,83,.014f},{481,106,486,107,.009f}},carbon,z);
            size_t first=mesh.triangles.size();
            Vec3 spindle=pedal(side,0);
            tube(bb,spindle-Vec3{0,0,.045f*side},.020f,carbon);
            tube(spindle-Vec3{0,0,.045f*side},spindle+Vec3{0,0,.045f*side},.022f,carbon);
            cranks.push_back({bb,first,{mesh.triangles.begin()+first,mesh.triangles.end()}});

        }
        Vec3 ring=bb+Vec3{0,0,.073f},cassette=rear+Vec3{0,0,.073f};
        hoop(ring,.168f,.125f,.009f,carbon);hoop(cassette,.093f,.026f,.013f,metal);
        for(int i=0;i<5;++i){float t=2*pi*i/5;tube(ring,ring+Vec3{.14f*std::cos(t),.14f*std::sin(t),0},.014f,carbon);}
        Vec3 pulley=cassette+Vec3{-.025f,-.18f,0};
        tube(cassette,pulley,.022f,carbon);
        tube(cassette+Vec3{0,.09f,0},ring+Vec3{0,.164f,0},.008f,metal);
        tube(pulley,ring-Vec3{0,.16f,0},.008f,metal);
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
        if(seated){
            oval({0,1.772f,lean},{.123f,.082f,.153f},{236,239,237},14);
            for(float stripe:{-.052f,0.f,.052f})
                oval({stripe,1.827f,lean},{.013f,.017f,.094f},{45,50,58});
            contour({0,1.02f,lean*.22f},{0,1.065f,lean*.30f},{{0,.175f,.122f},{1,.177f,.125f}},{242,196,58});
        }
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
                foot=riderPoint(pedal(-side,phase))+Vec3{0,.085f,-.05f};
                knee=bentJoint(hip,foot,.50f,{0,0,1});
            }
            contour(hip,knee,{{0,.096f,.102f},{.3f,.103f,.111f},{1,.066f,.074f}},seated?Color(34,40,51):denim);
            contour(knee,foot,{{0,.067f,.070f},{.31f,.077f,.084f},{1,.046f,.049f}},seated?skin:denim);
            if(seated)tube(foot,foot+(knee-foot)*.28f,.051f,{231,235,236});
            oval(foot+Vec3{0,-.022f,.049f},{.062f,.052f,.133f},seated?Color(227,232,234):shoe);
            oval(foot+Vec3{0,-.059f,.05f},{.063f,.018f,.132f},{180,177,165});
            Vec3 shoulder{side*.187f,1.392f,lean*.83f},elbow{side*.228f,1.12f,-.13f*swing};
            Vec3 hand=elbow+Vec3{0,-.238f,.04f-.13f*swing};
            if(seated){
                hand=riderPoint(hood(-side));
                elbow=bentJoint(shoulder,hand,.345f,{side*.15f,-1,-.3f});
            }
            Vec3 cuff=shoulder+(elbow-shoulder)*.55f;
            contour(shoulder,cuff,{{0,.075f,.080f},{.45f,.080f,.083f},{1,.065f,.066f}},jersey);
            contour(cuff,elbow,{{0,.060f,.061f},{1,.047f,.049f}},skin);
            contour(elbow,hand,{{0,.047f,.047f},{.25f,.054f,.053f},{1,.032f,.033f}},skin);
            oval(hand,{.041f,.057f,.042f},seated?Color(41,46,53):skin);
        }
    }
};
}



