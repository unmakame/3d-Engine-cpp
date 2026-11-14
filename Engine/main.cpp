#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "mesh.hpp"

using namespace sf;

namespace {
    constexpr int WINDOW_WIDTH = 1280;
    constexpr int WINDOW_HEIGHT = 720;
    constexpr float CAMERA_NEAR = 0.1f;
    constexpr float CAMERA_FAR = 1000.0f;

    struct RenderedTriangle {
        Triangle tri;
        float depth = 0.0f;
    };

    Vec3 worldToScreen(const Vec3& p, int width, int height) {
        return {
            (p.x + 1.0f) * 0.5f * static_cast<float>(width),
            (1.0f - (p.y + 1.0f) * 0.5f) * static_cast<float>(height),
            p.z,
            1.0f
        };
    }
}

int main() {
    RenderWindow window(VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), "Software 3D Renderer");
    window.setVerticalSyncEnabled(true);
    window.setFramerateLimit(120);
    window.setMouseCursorVisible(false);

    const Vector2i center(WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2);
    Mouse::setPosition(center, window);

    Mesh mesh;
    const std::filesystem::path modelPath = std::filesystem::path("Engine") / "teapot.obj";
    if (!mesh.loadFromFile(modelPath.string())) {
        if (!mesh.loadFromFile("teapot.obj")) {
            mesh.defineCube();
        }
    }

    Vec3 cameraPos(0.0f, 0.0f, -8.0f);
    float yaw = 0.0f;
    float pitch = 0.0f;
    const Vec3 worldUp(0.0f, 1.0f, 0.0f);
    const Vec3 lightDir = Vec3(1.0f, -0.5f, -0.7f).normalized();

    bool wireframe = false;
    bool mouseLookEnabled = true;
    bool autoRotate = true;

    bool keys[256] = {false};
    Clock fpsClock;
    Clock frameClock;
    float rotationY = 0.0f;

    while (window.isOpen()) {
        const float deltaTime = frameClock.restart().asSeconds();

        Event event;
        while (window.pollEvent(event)) {
            switch (event.type) {
                case Event::Closed:
                    window.close();
                    break;
                case Event::KeyPressed:
                    if (event.key.code == Keyboard::Escape) window.close();
                    if (event.key.code == Keyboard::Tab) wireframe = !wireframe;
                    if (event.key.code == Keyboard::LControl) mouseLookEnabled = !mouseLookEnabled;
                    if (event.key.code == Keyboard::R) autoRotate = !autoRotate;
                    keys[event.key.code] = true;
                    break;
                case Event::KeyReleased:
                    keys[event.key.code] = false;
                    break;
                case Event::MouseMoved:
                    if (mouseLookEnabled) {
                        const int dx = event.mouseMove.x - center.x;
                        const int dy = event.mouseMove.y - center.y;
                        yaw -= static_cast<float>(dx) * 0.003f;
                        pitch -= static_cast<float>(dy) * 0.003f;
                        pitch = std::clamp(pitch, -1.4f, 1.4f);
                        Mouse::setPosition(center, window);
                    }
                    break;
                default:
                    break;
            }
        }

        if (mouseLookEnabled) {
            const Vec3 forward(
                std::cos(pitch) * std::sin(yaw),
                std::sin(pitch),
                std::cos(pitch) * std::cos(yaw)
            );
            const Vec3 right = cross(forward, worldUp).normalized();
            Vec3 move(0.0f, 0.0f, 0.0f);

            if (keys[Keyboard::W]) move += forward;
            if (keys[Keyboard::S]) move -= forward;
            if (keys[Keyboard::A]) move -= right;
            if (keys[Keyboard::D]) move += right;
            if (keys[Keyboard::Space]) move += Vec3(0.0f, 1.0f, 0.0f);
            if (keys[Keyboard::LShift]) move -= Vec3(0.0f, 1.0f, 0.0f);

            if (move.length() > 0.0001f) {
                move.normalize();
                cameraPos += move * 6.0f * deltaTime;
            }
        }

        rotationY += autoRotate ? deltaTime * 0.75f : 0.0f;

        const Matrix4 viewMatrix = Matrix4::lookAt(cameraPos, cameraPos + Vec3(
            std::cos(pitch) * std::sin(yaw),
            std::sin(pitch),
            std::cos(pitch) * std::cos(yaw)
        ), worldUp);
        const Matrix4 projectionMatrix = Matrix4::perspective(90.0f, WINDOW_WIDTH / (float)WINDOW_HEIGHT, CAMERA_NEAR, CAMERA_FAR);

        std::vector<RenderedTriangle> drawList;

        for (const Triangle& tri : mesh.triangles) {
            Triangle transformed;
            const Matrix4 modelRotation = Matrix4::rotationY(rotationY) * Matrix4::rotationX(0.7f);

            for (int i = 0; i < 3; ++i) {
                transformed.p[i] = modelRotation.transform(tri.p[i]);
            }
            transformed.normal = cross(transformed.p[1] - transformed.p[0], transformed.p[2] - transformed.p[0]).normalized();

            const Vec3 center = (transformed.p[0] + transformed.p[1] + transformed.p[2]) * (1.0f / 3.0f);
            const Vec3 toCamera = cameraPos - center;
            if (dot(transformed.normal, toCamera) <= 0.0f) {
                continue;
            }

            std::vector<Triangle> clipped = { transformed };
            const Vec3 nearPlanePoint(0.0f, 0.0f, 0.2f);
            const Vec3 nearPlaneNormal(0.0f, 0.0f, 1.0f);

            std::vector<Triangle> nextClip;
            for (const Triangle& t : clipped) {
                const auto result = t.clipAgainstPlane(nearPlanePoint, nearPlaneNormal);
                nextClip.insert(nextClip.end(), result.begin(), result.end());
            }
            clipped = std::move(nextClip);

            for (const Triangle& clipTri : clipped) {
                Triangle cameraSpace;
                for (int i = 0; i < 3; ++i) {
                    cameraSpace.p[i] = viewMatrix.transform(clipTri.p[i]);
                }
                cameraSpace.normal = cross(cameraSpace.p[1] - cameraSpace.p[0], cameraSpace.p[2] - cameraSpace.p[0]).normalized();

                Triangle projected;
                for (int i = 0; i < 3; ++i) {
                    projected.p[i] = projectionMatrix.transform(cameraSpace.p[i]);
                }
                projected.normal = cameraSpace.normal;

                const float avgDepth = (projected.p[0].z + projected.p[1].z + projected.p[2].z) / 3.0f;
                drawList.push_back({ projected, avgDepth });
            }
        }

        std::sort(drawList.begin(), drawList.end(), [](const RenderedTriangle& a, const RenderedTriangle& b) {
            return a.depth > b.depth;
        });

        window.clear(sf::Color(18, 18, 24));

        for (const RenderedTriangle& item : drawList) {
            const Triangle& tri = item.tri;
            const float lightIntensity = std::max(0.0f, dot(-tri.normal.normalized(), lightDir.normalized()));
            const sf::Color baseColor(120 + static_cast<int>(100.0f * lightIntensity), 180 + static_cast<int>(60.0f * lightIntensity), 220);

            if (wireframe) {
                sf::VertexArray outline(sf::LineStrip, 4);
                for (int i = 0; i < 3; ++i) {
                    const Vec3& v = tri.p[i];
                    const float x = (v.x + 1.0f) * 0.5f * WINDOW_WIDTH;
                    const float y = (1.0f - (v.y + 1.0f) * 0.5f) * WINDOW_HEIGHT;
                    outline[i].position = sf::Vector2f(x, y);
                    outline[i].color = sf::Color::White;
                }
                outline[3].position = outline[0].position;
                outline[3].color = sf::Color::White;
                window.draw(outline);
            } else {
                sf::VertexArray polygon(sf::Triangles, 3);
                for (int i = 0; i < 3; ++i) {
                    const Vec3& v = tri.p[i];
                    const float x = (v.x + 1.0f) * 0.5f * WINDOW_WIDTH;
                    const float y = (1.0f - (v.y + 1.0f) * 0.5f) * WINDOW_HEIGHT;
                    polygon[i].position = sf::Vector2f(x, y);
                    polygon[i].color = baseColor;
                }
                window.draw(polygon);
            }
        }

        const float fps = 1.0f / std::max(0.0001f, fpsClock.restart().asSeconds());
        std::string title = "Software 3D Renderer | FPS: " + std::to_string(static_cast<int>(fps)) + " | Triangles: " + std::to_string(mesh.triangles.size());
        window.setTitle(title);
        window.display();
    }

    return 0;
}