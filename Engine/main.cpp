#include "scene.hpp"
#include "inspector.hpp"
#include <SFML/Graphics.hpp>

using namespace sf;

struct Face {
    Vertex vertices[3];
    float depth;
};

int main() {
    constexpr int width = 1120, height = 700;
    RenderWindow window(VideoMode(width,height), "Scene editor", Style::Titlebar | Style::Close);
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);
    const Color palette[] = {{90,195,245},{245,130,90},{160,220,110},{190,140,245},{245,210,105}};
    std::vector<Object> objects{makeObject(ModelKind::Teapot,{0,0,0})};
    size_t selected = 0;
    Vec3 camera{0,0,7};
    float yaw = 0, pitch = 0, lightAngle = 0.65f, brightness = 0.85f;
    bool wire = false, look = false;
    const Vector2i middle(width/2,height/2);
    Inspector panel(window);
    int lightType = 0;
    bool shadows = true;
    float ambient = 0.18f, elevation = 0.8f;
    const float floorY = -2.1f;
    constexpr float cycle = 6.2831853f;
    auto addObject = [&](ModelKind kind) {
        float offset = objects.empty() ? 0.f : (objects.size()%2 ? 2.6f : -2.6f);
        Vec3 direction{std::cos(pitch)*std::sin(yaw),std::sin(pitch),-std::cos(pitch)*std::cos(yaw)};
        Vec3 right{std::cos(yaw),0,std::sin(yaw)};
        objects.push_back(makeObject(kind,camera+direction*7+right*offset));
        selected = objects.size()-1;
    };
    Clock clock;
    const auto projection = Matrix4::perspective(55,float(width-Inspector::width)/height,0.1f,1000);
    while (window.isOpen()) {
        const float dt = std::min(clock.restart().asSeconds(),0.05f);
        Event event;
        while (window.pollEvent(event)) {
            if (!look) panel.event(event);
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
            if (key >= Keyboard::Num1 && key <= Keyboard::Num3) {
                addObject(static_cast<ModelKind>(key-Keyboard::Num1));
            }
            if (objects.empty()) continue;
            if (key == Keyboard::N) selected = (selected+1)%objects.size();
            auto& obj = objects[selected];
            if (key == Keyboard::C) obj.material = (obj.material+1)%std::size(palette);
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
        camera += (forward*axis(Keyboard::W,Keyboard::S)+right*axis(Keyboard::D,Keyboard::A)
                   +Vec3{0,float(axis(Keyboard::Space,Keyboard::LShift)),0})*dt*5;
        if (!objects.empty()) {
            objects[selected].position += Vec3{float(axis(Keyboard::Right,Keyboard::Left)),
                float(axis(Keyboard::Up,Keyboard::Down)),float(axis(Keyboard::PageDown,Keyboard::PageUp))}*dt*3;
        }
        lightAngle += axis(Keyboard::L,Keyboard::J)*dt*2;
        brightness = std::clamp(brightness+axis(Keyboard::I,Keyboard::K)*dt,0.f,1.f);
        Vec3 light = Vec3{std::sin(lightAngle),elevation,std::cos(lightAngle)}.normalized();
        const auto view = Matrix4::lookAt(camera,camera+forward,{0,1,0});
        std::vector<Face> faces;
        std::vector<Vertex> floorBatch, shadowBatch;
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
        for (int x=-12;x<12;++x) for (int z=-12;z<12;++z) {
            Color tile = (x+z)%2 ? Color(51,59,69) : Color(54,62,73);
            Vec3 a{float(x),floorY,float(z)}, b=a+Vec3{1,0,0}, c=a+Vec3{1,0,1}, d=a+Vec3{0,0,1};
            groundTriangle({a,b,c},tile,floorBatch);
            groundTriangle({a,c,d},tile,floorBatch);
        }
        Vec3 lamp = light*8;
        for (auto& obj : objects) {
            if (obj.playing) obj.time = std::fmod(obj.time+dt*obj.speed,cycle);
            Vec3 origin = obj.position;
            if (obj.bounce) origin.y += std::sin(obj.time)*obj.amplitude;
            auto rotation = Matrix4::rotationY(0.4f+(obj.spin ? obj.time : 0))*Matrix4::rotationX(0.18f);
            for (const auto& tri : obj.mesh.triangles) {
                Vec3 normal = rotation.transform(tri.normal);
                Vec3 first = rotation.transform(tri.p[0])+origin;
                Vec3 illumination = lightType==1 ? (lamp-first).normalized() : light;
                if (shadows && lightType!=2 && brightness>0 && dot(normal,illumination)>0) {
                    Triangle shadow;
                    bool valid = true;
                    for (int i=0;i<3;++i) {
                        Vec3 p = rotation.transform(tri.p[i])+origin;
                        Vec3 ray = lightType==1 ? lamp-p : light;
                        if (ray.y<=0.001f || p.y<floorY) { valid=false; break; }
                        shadow.p[i]=p-ray*((p.y-floorY)/ray.y);
                    }
                    if (valid) groundTriangle(shadow,Color(35,40,49),shadowBatch);
                }
                if (dot(normal,camera-first)<=0) continue;
                Triangle local;
                for (int i=0;i<3;++i) local.p[i] = view.transform(rotation.transform(tri.p[i])+origin);
                float shade = ambient + brightness*(1-ambient)*(lightType==2 ? 1.f : std::max(0.f,dot(normal,illumination)));
                Color color = palette[obj.material];
                color = Color(color.r*shade,color.g*shade,color.b*shade);
                for (auto& clipped : local.clipAgainstPlane({0,0,-0.1f},{0,0,-1})) {
                    Face face{};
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
        if (!floorBatch.empty()) window.draw(floorBatch.data(),floorBatch.size(),Triangles);
        if (!shadowBatch.empty()) window.draw(shadowBatch.data(),shadowBatch.size(),Triangles);
        for (const auto& face : faces) {
            if (wire) {
                Vertex outline[]{face.vertices[0],face.vertices[1],face.vertices[2],face.vertices[0]};
                window.draw(outline,4,LineStrip);
            } else window.draw(face.vertices,3,Triangles);
        }
        panel.begin();
        panel.heading(L"Объекты сцены");
        if (panel.button(L"+ Куб",0,3)) addObject(ModelKind::Cube);
        if (panel.button(L"+ Пирамида",1,3)) addObject(ModelKind::Pyramid);
        if (panel.button(L"+ Чайник",2,3)) addObject(ModelKind::Teapot);
        panel.row();
        if (!objects.empty()) {
            if (panel.button(L"<",0,5)) selected=(selected+objects.size()-1)%objects.size();
            panel.button(std::to_string(selected+1),1,5);
            if (panel.button(L">",2,5)) selected=(selected+1)%objects.size();
            if (panel.button(L"Цвет",3,5)) objects[selected].material=(objects[selected].material+1)%std::size(palette);
            if (panel.button(L"Удалить",4,5)) {
                objects.erase(objects.begin()+selected);
                selected=0;
            }
        }
        panel.row();
        if (!objects.empty()) {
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
        panel.end();
        window.display();
    }
}
