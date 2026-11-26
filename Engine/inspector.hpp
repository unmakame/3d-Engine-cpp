#pragma once
#include <SFML/Graphics.hpp>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <sstream>

class Inspector {
    sf::RenderWindow& window;
    sf::Font font;
    sf::Vector2f pointer, press;
    bool clicked = false, dragging = false;
    int active = -1, index = 0;
    float y = 12;
    void box(float x,float top,float w,float h,sf::Color color) {
        sf::RectangleShape r({w,h}); r.setPosition(x,top); r.setFillColor(color); window.draw(r);
    }
    void text(float x,float top,const sf::String& value,unsigned size,sf::Color color) {
        sf::Text t(value,font,size); t.setPosition(x,top); t.setFillColor(color); window.draw(t);
    }
public:
    static constexpr int width = 300;
    explicit Inspector(sf::RenderWindow& w) : window(w) {
        const char* root = std::getenv("WINDIR");
        if (!font.loadFromFile((std::filesystem::path(root ? root : "C:/Windows")/"Fonts/segoeui.ttf").string()))
            throw std::runtime_error("Unable to load Windows UI font");
    }
    void event(const sf::Event& e) {
        if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
            press = {float(e.mouseButton.x),float(e.mouseButton.y)};
            clicked = dragging = true;
        }
        if ((e.type == sf::Event::MouseButtonReleased && e.mouseButton.button == sf::Mouse::Left)
            || e.type == sf::Event::LostFocus) dragging = false;
    }
    void begin() {
        pointer = sf::Vector2f(sf::Mouse::getPosition(window));
        y = 10; index = 0;
        box(0,0,width,700,{30,34,43});
    }
    void heading(const sf::String& title) {
        text(14,y,title,16,{139,207,225}); y += 27;
    }
    bool button(const sf::String& label,int column,int count,bool on=false) {
        float w = (width-26.f)/count, x = 13+column*w;
        sf::FloatRect rect(x,y,w-3,25);
        box(x,y,w-3,25,on ? sf::Color(44,103,113) :
            rect.contains(pointer) ? sf::Color(76,86,103) : sf::Color(52,59,72));
        text(x+5,y+2,label,14,sf::Color::White);
        return clicked && rect.contains(press);
    }
    void bottom() { y=663; }
    void row() { y += 31; }
    void slider(const sf::String& label,float& v,float lo,float hi) {
        const int id = index++;
        sf::FloatRect rect(13,y,width-26,34);
        if (clicked && rect.contains(press)) active = id;
        if (active==id && (clicked || dragging)) {
            float x = dragging ? pointer.x : press.x;
            v = lo+(hi-lo)*std::clamp((x-14)/(width-28),0.f,1.f);
        }
        std::wostringstream value; value << std::fixed << std::setprecision(2) << v;
        text(14,y,label,13,{219,223,232}); text(width-55,y,value.str(),13,{170,195,208});
        box(14,y+24,width-28,3,{69,77,92});
        float amount = std::clamp((v-lo)/(hi-lo),0.f,1.f)*(width-28);
        box(14,y+24,amount,3,{92,187,200}); box(12+amount,y+20,5,11,{183,231,234});
        y += 36;
    }
    void end() { clicked=false; if (!dragging) active=-1; }
};
