#include "scene.hpp"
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
    Clock clock;
    const auto projection = Matrix4::perspective(55,float(width)/height,0.1f,1000);
    while (window.isOpen()) {
        const float dt = std::min(clock.restart().asSeconds(),0.05f);
        Event event;
        while (window.pollEvent(event)) {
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
                float offset = objects.empty() ? 0.f : (objects.size()%2 ? 2.6f : -2.6f);
                Vec3 direction{std::cos(pitch)*std::sin(yaw),std::sin(pitch),-std::cos(pitch)*std::cos(yaw)};
                Vec3 right{std::cos(yaw),0,std::sin(yaw)};
                objects.push_back(makeObject(static_cast<ModelKind>(key-Keyboard::Num1), camera+direction*7+right*offset));
                selected = objects.size()-1;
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
        Vec3 light = Vec3{std::sin(lightAngle),0.65f,std::cos(lightAngle)}.normalized();
        const auto view = Matrix4::lookAt(camera,camera+forward,{0,1,0});
        std::vector<Face> faces;
        for (auto& obj : objects) {
            if (obj.spin) obj.angle += dt*0.85f;
            if (obj.bounce) obj.phase += dt*2;
            Vec3 origin = obj.position + Vec3{0,std::sin(obj.phase)*0.65f,0};
            auto rotation = Matrix4::rotationY(obj.angle)*Matrix4::rotationX(0.18f);
            for (const auto& tri : obj.mesh.triangles) {
                Vec3 normal = rotation.transform(tri.normal);
                Vec3 first = rotation.transform(tri.p[0])+origin;
                if (dot(normal,camera-first)<=0) continue;
                Triangle local;
                for (int i=0;i<3;++i) local.p[i] = view.transform(rotation.transform(tri.p[i])+origin);
                float shade = 0.18f + brightness*0.82f*std::max(0.f,dot(normal,light));
                Color color = palette[obj.material];
                color = Color(color.r*shade,color.g*shade,color.b*shade);
                for (auto& clipped : local.clipAgainstPlane({0,0,-0.1f},{0,0,-1})) {
                    Face face{};
                    for (int i=0;i<3;++i) {
                        Vec3 p = projection.transform(clipped.p[i]);
                        face.vertices[i] = Vertex({(p.x+1)*width/2,(1-p.y)*height/2},color);
                        face.depth -= clipped.p[i].z/3;
                    }
                    faces.push_back(face);
                }
            }
        }
        std::sort(faces.begin(),faces.end(),[](const Face& a,const Face& b){ return a.depth>b.depth; });
        window.clear(Color(24,28,38));
        for (const auto& face : faces) {
            if (wire) {
                Vertex outline[]{face.vertices[0],face.vertices[1],face.vertices[2],face.vertices[0]};
                window.draw(outline,4,LineStrip);
            } else window.draw(face.vertices,3,Triangles);
        }
        std::string label = objects.empty() ? "Empty" : objects[selected].name+" #"+std::to_string(selected+1);
        window.setTitle("Scene | "+label+" | 1 Cube  2 Pyramid  3 Teapot  | N Select  C Color  R Spin  B Bounce  | J/L Light  I/K Power");
        window.display();
    }
}
