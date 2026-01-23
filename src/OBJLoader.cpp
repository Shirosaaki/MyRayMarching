#include "OBJLoader.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {

struct ObjIndex {
    int v{-1};
    int vt{-1};
    int vn{-1};
};

ObjIndex parseIndex(const std::string& token) {
    ObjIndex idx;
    std::stringstream ss(token);
    std::string part;
    int i = 0;
    while (std::getline(ss, part, '/')) {
        if (!part.empty()) {
            int value = std::stoi(part);
            if (value < 0) {
                value = -value;
            }
            if (i == 0) idx.v = value - 1;
            if (i == 1) idx.vt = value - 1;
            if (i == 2) idx.vn = value - 1;
        }
        ++i;
    }
    return idx;
}

} // namespace

Mesh OBJLoader::load(const std::string& path, const Color& color, const Material& material) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Failed to open OBJ: " + path);
    }

    std::vector<Vec3> positions;
    std::vector<Vec3> normals;
    std::vector<Vec3> uvs;

    Mesh mesh;
    std::string line;
    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string type;
        ss >> type;
        if (type == "v") {
            float x, y, z;
            ss >> x >> y >> z;
            positions.emplace_back(x, y, z);
        } else if (type == "vn") {
            float x, y, z;
            ss >> x >> y >> z;
            normals.emplace_back(x, y, z);
        } else if (type == "vt") {
            float u, v;
            ss >> u >> v;
            uvs.emplace_back(u, v, 0.0f);
        } else if (type == "f") {
            std::vector<ObjIndex> face;
            std::string tok;
            while (ss >> tok) {
                face.push_back(parseIndex(tok));
            }
            if (face.size() < 3) continue;
            for (size_t i = 1; i + 1 < face.size(); ++i) {
                ObjIndex a = face[0];
                ObjIndex b = face[i];
                ObjIndex c = face[i + 1];

                Vertex va;
                Vertex vb;
                Vertex vc;
                va.position = positions.at(static_cast<size_t>(a.v));
                vb.position = positions.at(static_cast<size_t>(b.v));
                vc.position = positions.at(static_cast<size_t>(c.v));

                if (a.vn >= 0 && b.vn >= 0 && c.vn >= 0) {
                    va.normal = normals.at(static_cast<size_t>(a.vn));
                    vb.normal = normals.at(static_cast<size_t>(b.vn));
                    vc.normal = normals.at(static_cast<size_t>(c.vn));
                    va.hasNormal = vb.hasNormal = vc.hasNormal = true;
                }

                if (a.vt >= 0 && b.vt >= 0 && c.vt >= 0) {
                    va.uv = uvs.at(static_cast<size_t>(a.vt));
                    vb.uv = uvs.at(static_cast<size_t>(b.vt));
                    vc.uv = uvs.at(static_cast<size_t>(c.vt));
                    va.hasUV = vb.hasUV = vc.hasUV = true;
                }

                mesh.triangles.emplace_back(va, vb, vc, color, material);
            }
        }
    }

    return mesh;
}
