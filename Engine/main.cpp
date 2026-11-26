#include "scene.hpp"
#include "dialogs.hpp"
#include "ride.hpp"
#include "inspector.hpp"
#include <SFML/Graphics.hpp>

using namespace sf;

struct Face {
    Vertex vertices[3];
    float depth;
    size_t owner;
};

int main() {
    constexpr int width = 1120, height = 700;
    RenderWindow window(VideoMode(width,height), "Scene editor", Style::Titlebar | Style::Close);
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);
    std::vector<Object> objects{makeObject(ModelKind::Teapot,{0,0,0})};
    size_t selected = 0;
    Vec3 camera{0,0,7};
    float yaw = 0, pitch = 0, lightAngle = std::atan2(1.8f,1.f), brightness = 0.85f;
    bool wire = false, look = false;
    const Vector2i middle(width/2,height/2);
    Inspector panel(window);
    int lightType = 0;
    bool walking=false, lampGrab=false, displayMaterials=false;
    size_t walker=0;
    Ride ride;
    bool draggingScene=false;
    Vector2i lastMouse;
    Vec3 lamp{1.8f,1.45f,1.f};
    Vector2f lampScreen;
    bool lampVisible=false;
    std::vector<Face> faces;
    Texture floorPhoto,wallPhoto;
    bool shadows = true;
    float ambient = 0.18f, elevation = 1.45f/std::hypot(1.8f,1.f);
    const float floorY = -2.1f;
    constexpr float cycle = 6.2831853f;
    auto addObject = [&](ModelKind kind) {
        float offset = objects.empty() ? 0.f : (objects.size()%2 ? 2.6f : -2.6f);
        Vec3 direction{std::cos(pitch)*std::sin(yaw),std::sin(pitch),-std::cos(pitch)*std::cos(yaw)};
        Vec3 right{std::cos(yaw),0,std::sin(yaw)};
        objects.push_back(makeObject(kind,camera+direction*7+right*offset));
        selected = objects.size()-1;
        if(kind==ModelKind::Person)objects.back().position.y=floorY;
    };
    Clock clock;
    const auto projection = Matrix4::perspective(55,float(width-Inspector::width)/height,0.1f,1000);
    while (window.isOpen()) {
        const float dt = std::min(clock.restart().asSeconds(),0.05f);
        Event event;
        while (window.pollEvent(event)) {
            if (!look) panel.event(event);
            const Vec3 aim{std::cos(pitch)*std::sin(yaw),std::sin(pitch),-std::cos(pitch)*std::cos(yaw)};
            if(event.type==Event::MouseWheelScrolled && event.mouseWheelScroll.x>=Inspector::width)
                camera+=aim*(event.mouseWheelScroll.delta*.65f);
            if(!look && !walking && event.type==Event::MouseButtonPressed && event.mouseButton.button==Mouse::Left && event.mouseButton.x>=Inspector::width){
                lastMouse={event.mouseButton.x,event.mouseButton.y};
                Vector2f pos(lastMouse), d=pos-lampScreen;
                lampGrab=lampVisible && d.x*d.x+d.y*d.y<180;
                draggingScene=lampGrab;
                if(!lampGrab)for(auto it=faces.rbegin();it!=faces.rend();++it){
                    auto side=[&](int i,int j){
                        auto a=it->vertices[i].position,b=it->vertices[j].position;
                        return (b.x-a.x)*(pos.y-a.y)-(b.y-a.y)*(pos.x-a.x);
                    };
                    float a=side(0,1),b=side(1,2),c=side(2,0);
                    if(it->owner<objects.size() && ((a>=0&&b>=0&&c>=0)||(a<=0&&b<=0&&c<=0))){
                        selected=it->owner;draggingScene=true;break;
                    }
                }
            }
            if(event.type==Event::MouseMoved && draggingScene && (lampGrab || selected<objects.size())){
                Vector2i pos{event.mouseMove.x,event.mouseMove.y}, delta=pos-lastMouse;
                lastMouse=pos;
                Vec3& target=lampGrab ? lamp : objects[selected].position;
                Vec3 right=cross(aim,{0,1,0}).normalized();
                Vec3 up=cross(right,aim);
                float scale=2*std::tan(55.f*models::pi/360)*std::max(.2f,dot(target-camera,aim))/height;
                target+=(right*float(delta.x)-up*float(delta.y))*scale;
                if(lampGrab){
                    lamp.y=std::max(.15f,lamp.y);
                    lightAngle=std::atan2(lamp.x,lamp.z);
                    elevation=lamp.y/std::max(.01f,std::hypot(lamp.x,lamp.z));
                }
            }
            if(event.type==Event::LostFocus || event.type==Event::MouseButtonReleased) draggingScene=false;
            if (event.type == Event::Closed) window.close();
            if (event.type == Event::LostFocus) {
                look = false;
                window.setMouseCursorVisible(true);
            }
            if (event.type == Event::MouseMoved && look) {
                yaw += (event.mouseMove.x-middle.x)*0.003f;
                pitch = std::clamp(pitch-(event.mouseMove.y-middle.y)*0.003f,-1.4f,1.4f);
                Mouse::setPosition(middle,window);
            }
            if (event.type != Event::KeyPressed) continue;
            auto key = event.key.code;
            if (key == Keyboard::Escape) window.close();
            if (key == Keyboard::Tab) wire = !wire;
            if (key == Keyboard::LControl) {
                look = !look;
                window.setMouseCursorVisible(!look);
                if (look) Mouse::setPosition(middle,window);
            }
            if (walking) {
                if(key==Keyboard::Space)ride.jump();
                if(key==Keyboard::E)ride.mount(objects,walker,floorY);
                if(key==Keyboard::H)ride.wear(objects,walker,floorY);
                continue;
            }
            if (key >= Keyboard::Num1 && key <= Keyboard::Num3) {
                addObject(static_cast<ModelKind>(key-Keyboard::Num1));
            }
            if (objects.empty()) continue;
            if (key == Keyboard::N) selected = (selected+1)%objects.size();
            auto& obj = objects[selected];
            if (key == Keyboard::C) chooseColor(window.getSystemHandle(),obj.tint);
            if (key == Keyboard::R) obj.spin = !obj.spin;
            if (key == Keyboard::B) obj.bounce = !obj.bounce;
            if (key == Keyboard::Delete) {
                objects.erase(objects.begin()+selected);
                selected = 0;
            }
        }
        if (!window.isOpen()) break;
        auto held = [&](Keyboard::Key key) { return window.hasFocus() && Keyboard::isKeyPressed(key); };
        auto axis = [&](Keyboard::Key plus, Keyboard::Key minus) { return int(held(plus))-int(held(minus)); };
        Vec3 forward{std::cos(pitch)*std::sin(yaw),std::sin(pitch),-std::cos(pitch)*std::cos(yaw)};
        Vec3 right = cross(forward,{0,1,0}).normalized();
        if(walking && walker<objects.size()){
            Vec3 before=objects[walker].position;
            Vec3 movement=Vec3{std::sin(yaw),0,-std::cos(yaw)}*axis(Keyboard::W,Keyboard::S)+right*axis(Keyboard::D,Keyboard::A);
            ride.tick(objects,walker,dt,floorY,held(Keyboard::W),axis(Keyboard::A,Keyboard::D),movement,held(Keyboard::S));
            Vec3 travel=objects[walker].position-before;
            camera+=Vec3{travel.x,0,travel.z};
        } else camera += (forward*axis(Keyboard::W,Keyboard::S)+right*axis(Keyboard::D,Keyboard::A)
                   +Vec3{0,float(axis(Keyboard::Space,Keyboard::LShift)),0})*dt*5;
        if (!walking && !objects.empty()) {
            objects[selected].position += Vec3{float(axis(Keyboard::Right,Keyboard::Left)),
                float(axis(Keyboard::Up,Keyboard::Down)),float(axis(Keyboard::PageDown,Keyboard::PageUp))}*dt*3;
        }
        float previousAngle=lightAngle,previousElevation=elevation;
        lightAngle += axis(Keyboard::L,Keyboard::J)*dt*2;
        brightness = std::clamp(brightness+axis(Keyboard::I,Keyboard::K)*dt,0.f,1.f);
        Vec3 light = Vec3{std::sin(lightAngle),elevation,std::cos(lightAngle)}.normalized();
        const auto view = Matrix4::lookAt(camera,camera+forward,{0,1,0});
        advanceDebris(objects,dt,floorY);
        faces.clear();
        std::vector<Vertex> floorBatch, wallBatch, shadowBatch;
        auto project = [&](const Vec3& p, Color color) {
            Vec3 q = projection.transform(p);
            return Vertex({Inspector::width+(q.x+1)*(width-Inspector::width)/2,(1-q.y)*height/2},color);
        };
        auto groundTriangle = [&](const Triangle& world, Color color, std::vector<Vertex>& batch) {
            Triangle local;
            for (int i=0;i<3;++i) local.p[i]=view.transform(world.p[i]);
            for (const auto& clipped : local.clipAgainstPlane({0,0,-0.1f},{0,0,-1}))
                for (const auto& p : clipped.p) batch.push_back(project(p,color));
        };
        auto surface=[&](Triangle tri,Color base,std::vector<Vertex>& batch,const Texture& tex,int plane){
            size_t start=batch.size();
            auto size=tex.getSize();
            groundTriangle(tri,size.x?Color::White:base,batch);
            if(!size.x)return;
            // Recover each clipped vertex on the surface by intersecting its screen ray.
            for(size_t i=start;i<batch.size();++i){
                auto pixel=batch[i].position;
                float nx=2*(pixel.x-Inspector::width)/(width-Inspector::width)-1, ny=1-2*pixel.y/height;
                Vec3 ray=forward+right*(nx/projection.m[0][0])+cross(right,forward)*(ny/projection.m[1][1]);
                float t=plane==0?(floorY-camera.y)/ray.y:plane==1?(tri.p[0].z-camera.z)/ray.z:(tri.p[0].x-camera.x)/ray.x;
                Vec3 hit=camera+ray*t;
                float u=((plane==2?hit.z:hit.x)+12)/24;
                float v=plane==0?(hit.z+12)/24:1-(hit.y-floorY)/8;
                batch[i].texCoords={u*size.x,v*size.y};
            }
        };
        for (int x=-12;x<12;++x) for (int z=-12;z<12;++z) {
            Color tile = (x+z)%2 ? Color(51,59,69) : Color(54,62,73);
            Vec3 a{float(x),floorY,float(z)}, b=a+Vec3{1,0,0}, c=a+Vec3{1,0,1}, d=a+Vec3{0,0,1};
            surface({a,b,c},tile,floorBatch,floorPhoto,0);
            surface({a,c,d},tile,floorBatch,floorPhoto,0);
        }
        for(int wall=0;wall<4;++wall){
            bool alongX=wall<2;
            float fixed=wall%2?12.f:-12.f;
            if((alongX?camera.z:camera.x)*fixed>=144)continue;
            auto corner=[&](float horizontal,float vertical){return alongX?Vec3{horizontal,vertical,fixed}:Vec3{fixed,vertical,horizontal};};
            for(int i=-12;i<12;++i)for(int j=0;j<8;++j){
                Vec3 a=corner(i,floorY+j),b=corner(i+1,floorY+j),c=corner(i+1,floorY+j+1),d=corner(i,floorY+j+1);
                surface({a,b,c},{38,44,54},wallBatch,wallPhoto,alongX?1:2);
                surface({a,c,d},{38,44,54},wallBatch,wallPhoto,alongX?1:2);
            }
        }
        for (auto& obj : objects) {
            if (obj.playing && obj.kind!=ModelKind::Person) obj.time = std::fmod(obj.time+dt*obj.speed,cycle);
            Vec3 origin = obj.position;
            if (obj.bounce) origin.y += std::sin(obj.time)*obj.amplitude;
            auto rotation = Matrix4::rotationY(0.4f+(obj.spin ? obj.time : 0))*Matrix4::rotationX(0.18f);
            if(obj.posed || obj.kind==ModelKind::Person)rotation=Matrix4::rotationY(obj.facing);
            for (const auto& tri : obj.mesh.triangles) {
                Vec3 normal = rotation.transform(tri.normal);
                Vec3 first = rotation.transform(tri.p[0])*obj.scale+origin;
                Vec3 illumination = lightType==1 ? (lamp-first).normalized() : light;
                if (shadows && lightType!=2 && brightness>0 && dot(normal,illumination)>0) {
                    Triangle shadow;
                    bool valid = true;
                    for (int i=0;i<3;++i) {
                        Vec3 p = rotation.transform(tri.p[i])*obj.scale+origin;
                        Vec3 ray = lightType==1 ? lamp-p : light;
                        if (ray.y<=0.001f || p.y<floorY) { valid=false; break; }
                        shadow.p[i]=p-ray*((p.y-floorY)/ray.y);
                    }
                    if (valid) groundTriangle(shadow,Color(35,40,49),shadowBatch);
                }
                if (dot(normal,camera-first)<=0) continue;
                Triangle local;
                for (int i=0;i<3;++i) local.p[i] = view.transform(rotation.transform(tri.p[i])*obj.scale+origin);
                float shade = ambient + brightness*(1-ambient)*(lightType==2 ? 1.f : std::max(0.f,dot(normal,illumination)));
                Color color=obj.tint;
                if(!obj.parts.empty()){
                    Color part=obj.parts[&tri-obj.mesh.triangles.data()];
                    color=(obj.kind==ModelKind::Person && part!=Color::White)?part:color*part;
                }
                color = Color(color.r*shade,color.g*shade,color.b*shade);
                for (auto& clipped : local.clipAgainstPlane({0,0,-0.1f},{0,0,-1})) {
                    Face face{}; face.owner=&obj-objects.data();
                    for (int i=0;i<3;++i) {
                        face.vertices[i] = project(clipped.p[i],color);
                        face.depth -= clipped.p[i].z/3;
                    }
                    faces.push_back(face);
                }
            }
        }
        std::sort(faces.begin(),faces.end(),[](const Face& a,const Face& b){ return a.depth>b.depth; });
        window.clear(Color(24,28,38));
        if (!wallBatch.empty()) window.draw(wallBatch.data(),wallBatch.size(),Triangles,wallPhoto.getSize().x?&wallPhoto:nullptr);
        if (!floorBatch.empty()) window.draw(floorBatch.data(),floorBatch.size(),Triangles,floorPhoto.getSize().x?&floorPhoto:nullptr);
        if (!shadowBatch.empty()) window.draw(shadowBatch.data(),shadowBatch.size(),Triangles);
        for (const auto& face : faces) {
            if (wire) {
                Vertex outline[]{face.vertices[0],face.vertices[1],face.vertices[2],face.vertices[0]};
                window.draw(outline,4,LineStrip);
            } else window.draw(face.vertices,3,Triangles);
        }
        Vec3 lampLocal=view.transform(lamp);
        lampVisible=!walking && lightType!=2 && lampLocal.z<-.1f;
        if(lampVisible){
            lampScreen=project(lampLocal,Color::White).position;
            CircleShape marker(9);marker.setOrigin(9,9);marker.setPosition(lampScreen);
            marker.setFillColor({255,210,88});marker.setOutlineThickness(2);marker.setOutlineColor({80,59,29});window.draw(marker);
        }
        panel.begin();
        if(walking){
            panel.heading(L"Прогулка");
            panel.heading(ride.bike==Ride::none?L"WASD — ходьба":L"W — газ, A/D — поворот");
            panel.heading(ride.bike==Ride::none?L"Пробел — прыжок":L"S — резкое торможение");
            if(panel.button(ride.bike==Ride::none?L"E   Сесть на велосипед":L"E   Сойти с велосипеда",0,1))ride.mount(objects,walker,floorY);
            panel.row();
            if(panel.button(ride.hat==Ride::none?L"H   Надеть чайник":L"H   Снять чайник",0,1))ride.wear(objects,walker,floorY);
            panel.row();
            if(ride.bike!=Ride::none)panel.heading(sf::String(std::to_wstring(int(ride.speed*3.6f)))+L" км/ч");
            panel.heading(ride.status);
            panel.heading(L"Колесо — приближение");
        } else {
        panel.heading(L"Объекты сцены");
        if (panel.button(L"+ Куб",0,3)) addObject(ModelKind::Cube);
        if (panel.button(L"+ Пирамида",1,3)) addObject(ModelKind::Pyramid);
        if (panel.button(L"+ Чайник",2,3)) addObject(ModelKind::Teapot);
        panel.row();
        if(panel.button(L"+ Мяч",0,3))addObject(ModelKind::Ball);
        if(panel.button(L"+ Colnago",1,3))addObject(ModelKind::Bike);
        if(panel.button(L"+ Человек",2,3))addObject(ModelKind::Person);
        panel.row();
        if (!objects.empty()) {
            if (panel.button(L"<",0,5)) selected=(selected+objects.size()-1)%objects.size();
            panel.button(std::to_string(selected+1),1,5);
            if (panel.button(L">",2,5)) selected=(selected+1)%objects.size();
            if (panel.button(L"RGB",3,5)) chooseColor(window.getSystemHandle(),objects[selected].tint);
            if (panel.button(L"Удалить",4,5)) {
                objects.erase(objects.begin()+selected);
                selected=0;
            }
        }
        panel.row();
        if(panel.button(L"Объект",0,2,!displayMaterials))displayMaterials=false;
        if(panel.button(L"Свет и материалы",1,2,displayMaterials))displayMaterials=true;
        panel.row();
        if (!displayMaterials && !objects.empty()) {
            auto& o=objects[selected];
            panel.heading(sf::String(L"Положение  /  ")+o.name);
            panel.slider("X",o.position.x,-12,12);
            panel.slider("Y",o.position.y,-2,8);
            panel.slider("Z",o.position.z,-12,12);
            panel.heading(L"Анимация");
            if (panel.button(o.playing ? L"Пауза" : L"Пуск",0,3,o.playing)) o.playing=!o.playing;
            if (panel.button(L"Вращение",1,3,o.spin)) o.spin=!o.spin;
            if (panel.button(L"Подъём",2,3,o.bounce)) o.bounce=!o.bounce;
            panel.row();
            panel.slider(L"Позиция в цикле",o.time,0,cycle);
            panel.slider(L"Скорость",o.speed,0.1f,4);
            panel.slider(L"Амплитуда подъёма",o.amplitude,0,2);
        }
        if(displayMaterials){
        panel.heading(L"Освещение");
        if (panel.button(L"Направленный",0,3,lightType==0)) lightType=0;
        if (panel.button(L"Точечный",1,3,lightType==1)) lightType=1;
        if (panel.button(L"Рассеянный",2,3,lightType==2)) lightType=2;
        panel.row();
        panel.slider(L"Яркость",brightness,0,1);
        panel.slider(L"Фоновый свет",ambient,0,1);
        panel.slider(L"Азимут",lightAngle,-3.14159f,3.14159f);
        panel.slider(L"Высота света",elevation,0.25f,2.5f);
        if (panel.button(L"Тени на полу",0,2,shadows)) shadows=!shadows;
        if (panel.button(L"Каркас",1,2,wire)) wire=!wire;
        panel.row();
        panel.heading(L"Фотографии");
        if(panel.button(L"Фото на пол…",0,2))choosePhoto(window.getSystemHandle(),floorPhoto);
        if(panel.button(L"Фото на стены…",1,2))choosePhoto(window.getSystemHandle(),wallPhoto);
        }
        }
        panel.bottom();
        if(panel.button(L"Редактор",0,2,!walking) && walking){
            ride.speed=0;ride.airborne=false;
            if(ride.bike!=Ride::none)ride.mount(objects,walker,floorY);
            if(ride.hat!=Ride::none)ride.wear(objects,walker,floorY);
            objects[walker].position.y=floorY;walking=false;ride=Ride{};
        }
        if(panel.button(L"Прогулка",1,2,walking) && !walking){
            if(objects.empty() || objects[selected].kind!=ModelKind::Person){
                auto found=std::find_if(objects.begin(),objects.end(),[](const Object& o){return o.kind==ModelKind::Person;});
                if(found==objects.end())addObject(ModelKind::Person);
                else selected=found-objects.begin();
            }
            walker=selected; walking=true; objects[walker].position.y=floorY;
            camera=objects[walker].position+Vec3{0,2,5}; yaw=0;pitch=-.16f;
        }
        if(previousAngle!=lightAngle || previousElevation!=elevation){
            float radius=std::max(.2f,std::hypot(lamp.x,lamp.z));
            lamp={radius*std::sin(lightAngle),radius*elevation,radius*std::cos(lightAngle)};
        }
        panel.end();
        window.display();
    }
}

