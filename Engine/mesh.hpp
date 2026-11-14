#pragma once

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "mathem.hpp"

struct Triangle {
    Vec3 p[3];
    Vec3 normal{0.0f, 0.0f, 0.0f, 1.0f};

    Triangle() = default;

    Triangle(const Vec3& a, const Vec3& b, const Vec3& c) {
        p[0] = a; p[1] = b; p[2] = c;
        normal = cross(b - a, c - a).normalized();
    }

    static Triangle fromPoints(const Vec3& a, const Vec3& b, const Vec3& c) {
        return Triangle(a, b, c);
    }

    std::vector<Triangle> clipAgainstPlane(const Vec3& planePoint, const Vec3& planeNormal) const {
        const Vec3 n = planeNormal.normalized();
        std::vector<Vec3> insidePoints;
        std::vector<Vec3> outsidePoints;

        for (int i = 0; i < 3; ++i) {
            if (signedDistanceToPlane(p[i], planePoint, n) >= 0.0f) {
                insidePoints.push_back(p[i]);
            } else {
                outsidePoints.push_back(p[i]);
            }
        }

        if (insidePoints.empty()) return {};
        if (insidePoints.size() == 3) return {*this};

        std::vector<Triangle> result;
        if (insidePoints.size() == 1 && outsidePoints.size() == 2) {
            const Vec3 a = insidePoints[0];
            const Vec3 b = intersectPlane(a, outsidePoints[0], planePoint, n);
            const Vec3 c = intersectPlane(a, outsidePoints[1], planePoint, n);
            result.push_back(Triangle::fromPoints(a, b, c));
            result.back().normal = normal;
            return result;
        }

        if (insidePoints.size() == 2 && outsidePoints.size() == 1) {
            const Vec3 a = insidePoints[0];
            const Vec3 b = insidePoints[1];
            const Vec3 c = intersectPlane(a, outsidePoints[0], planePoint, n);
            const Vec3 d = intersectPlane(b, outsidePoints[0], planePoint, n);

            Triangle t1 = Triangle::fromPoints(a, b, c);
            Triangle t2 = Triangle::fromPoints(b, d, c);
            t1.normal = normal; t2.normal = normal;
            result.push_back(t1); result.push_back(t2);
            return result;
        }

        return {};
    }
};

class Mesh {
public:
    std::vector<Triangle> triangles;

    Mesh() = default;

    bool loadFromFile(const std::string& fileName) {
        std::ifstream file(fileName);
        if (!file.is_open()) return false;

        std::vector<Vec3> vertices;
        triangles.clear();

        std::string line;
        while (std::getline(file, line)) {
            if (line.empty()) continue;

            if (line[0] == 'v' && std::isspace(static_cast<unsigned char>(line[1]))) {
                std::istringstream iss(line);
                char v = ' ';
                Vec3 vertex;
                iss >> v >> vertex.x >> vertex.y >> vertex.z;
                vertices.push_back(vertex);
            }
            else if (line[0] == 'f' && std::isspace(static_cast<unsigned char>(line[1]))) {
                std::istringstream iss(line);
                std::string token;
                std::vector<int> faceIndices;
                iss >> token;
                while (iss >> token) {
                    const std::string::size_type slash = token.find('/');
                    const std::string indexPart = (slash == std::string::npos) ? token : token.substr(0, slash);
                    if (!indexPart.empty()) {
                        faceIndices.push_back(std::stoi(indexPart));
                    }
                    if (faceIndices.size() == 3) break;
                }

                if (faceIndices.size() >= 3) {
                    Triangle t(vertices[faceIndices[0] - 1], vertices[faceIndices[1] - 1], vertices[faceIndices[2] - 1]);
                    triangles.push_back(t);
                }
            }
        }

        return !triangles.empty();
    }

    void defineCube() {
        triangles.clear();

        triangles.push_back(Triangle::fromPoints({0, 0, 0}, {0, 1, 0}, {1, 1, 0}));
        triangles.push_back(Triangle::fromPoints({0, 0, 0}, {1, 1, 0}, {1, 0, 0}));
        triangles.push_back(Triangle::fromPoints({1, 0, 0}, {1, 1, 0}, {1, 1, 1}));
        triangles.push_back(Triangle::fromPoints({1, 0, 0}, {1, 1, 1}, {1, 0, 1}));
        triangles.push_back(Triangle::fromPoints({1, 0, 1}, {1, 1, 1}, {0, 1, 1}));
        triangles.push_back(Triangle::fromPoints({1, 0, 1}, {0, 1, 1}, {0, 0, 1}));
        triangles.push_back(Triangle::fromPoints({0, 0, 1}, {0, 1, 1}, {0, 1, 0}));
        triangles.push_back(Triangle::fromPoints({0, 0, 1}, {0, 1, 0}, {0, 0, 0}));
        triangles.push_back(Triangle::fromPoints({0, 1, 0}, {0, 1, 1}, {1, 1, 1}));
        triangles.push_back(Triangle::fromPoints({0, 1, 0}, {1, 1, 1}, {1, 1, 0}));
        triangles.push_back(Triangle::fromPoints({1, 0, 1}, {0, 0, 1}, {0, 0, 0}));
        triangles.push_back(Triangle::fromPoints({1, 0, 1}, {0, 0, 0}, {1, 0, 0}));
    }
};