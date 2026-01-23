#include "SceneLoader.hpp"

#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

#include "Cone.hpp"
#include "Cylinder.hpp"
#include "Math.hpp"
#include "Mesh.hpp"
#include "OBJLoader.hpp"
#include "Plane.hpp"
#include "SDFPrimitive.hpp"
#include "Sphere.hpp"
#include "Triangle.hpp"

namespace {

enum class TokenType {
    Identifier,
    Number,
    String,
    Symbol,
    End
};

struct Token {
    TokenType type{TokenType::End};
    std::string text;
    double number{0.0};
    int line{1};
    int col{1};
};

class Lexer {
public:
    explicit Lexer(std::string src) : source(std::move(src)) {}

    Token next() {
        skipWhitespaceAndComments();
        if (pos >= source.size()) {
            return makeToken(TokenType::End, "");
        }

        char c = source[pos];
        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            return identifier();
        }
        if (std::isdigit(static_cast<unsigned char>(c)) || c == '-' || c == '+') {
            return number();
        }
        if (c == '"') {
            return string();
        }
        if (isSymbol(c)) {
            pos++;
            return makeToken(TokenType::Symbol, std::string(1, c));
        }

        std::ostringstream oss;
        oss << "Unexpected character '" << c << "' at " << line << ":" << col;
        throw std::runtime_error(oss.str());
    }

private:
    std::string source;
    size_t pos{0};
    int line{1};
    int col{1};

    Token makeToken(TokenType type, std::string text) {
        Token t;
        t.type = type;
        t.text = std::move(text);
        t.line = line;
        t.col = col;
        return t;
    }

    bool isSymbol(char c) const {
        return c == '{' || c == '}' || c == '(' || c == ')' || c == '=' || c == ';' || c == ':' || c == ',';
    }

    void advance() {
        if (pos < source.size()) {
            if (source[pos] == '\n') {
                line++;
                col = 1;
            } else {
                col++;
            }
            pos++;
        }
    }

    void skipWhitespaceAndComments() {
        while (pos < source.size()) {
            char c = source[pos];
            if (std::isspace(static_cast<unsigned char>(c))) {
                advance();
                continue;
            }
            if (c == '#') {
                while (pos < source.size() && source[pos] != '\n') {
                    advance();
                }
                continue;
            }
            if (c == '/' && pos + 1 < source.size() && source[pos + 1] == '/') {
                while (pos < source.size() && source[pos] != '\n') {
                    advance();
                }
                continue;
            }
            break;
        }
    }

    Token identifier() {
        size_t start = pos;
        int startCol = col;
        while (pos < source.size()) {
            char c = source[pos];
            if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_') {
                break;
            }
            advance();
        }
        Token t;
        t.type = TokenType::Identifier;
        t.text = source.substr(start, pos - start);
        t.line = line;
        t.col = startCol;
        return t;
    }

    Token number() {
        size_t start = pos;
        int startCol = col;
        while (pos < source.size()) {
            char c = source[pos];
            if (!(std::isdigit(static_cast<unsigned char>(c)) || c == '.' || c == '-' || c == '+' || c == 'e' || c == 'E')) {
                break;
            }
            advance();
        }
        Token t;
        t.type = TokenType::Number;
        t.text = source.substr(start, pos - start);
        t.number = std::strtod(t.text.c_str(), nullptr);
        t.line = line;
        t.col = startCol;
        return t;
    }

    Token string() {
        int startCol = col;
        advance();
        std::ostringstream oss;
        while (pos < source.size() && source[pos] != '"') {
            oss << source[pos];
            advance();
        }
        if (pos >= source.size()) {
            throw std::runtime_error("Unterminated string literal");
        }
        advance();
        Token t;
        t.type = TokenType::String;
        t.text = oss.str();
        t.line = line;
        t.col = startCol;
        return t;
    }
};

class Parser {
public:
    explicit Parser(std::vector<Token> toks) : tokens(std::move(toks)) {}

    Scene parseScene() {
        Scene scene;
        while (!check(TokenType::End)) {
            std::string block = expectIdentifier("Expected block name");
            expectSymbol(":");
            expectSymbol("{");
            if (block == "camera") {
                parseCamera(scene);
            } else if (block == "primitives") {
                parsePrimitives(scene);
            } else if (block == "lights") {
                parseLights(scene);
            } else if (block == "keys") {
                parseKeys(scene);
            } else {
                error("Unknown top-level block: " + block);
            }
            expectSymbol("}");
            matchSymbol(";");
        }
        return scene;
    }

private:
    std::vector<Token> tokens;
    size_t index{0};

    bool check(TokenType type) const {
        return index < tokens.size() && tokens[index].type == type;
    }

    bool checkSymbol(const std::string& sym) const {
        return index < tokens.size() && tokens[index].type == TokenType::Symbol && tokens[index].text == sym;
    }

    const Token& peek() const {
        return tokens[index];
    }

    const Token& advance() {
        return tokens[index++];
    }

    void error(const std::string& message) const {
        std::ostringstream oss;
        if (index < tokens.size()) {
            oss << message << " at " << tokens[index].line << ":" << tokens[index].col;
        } else {
            oss << message << " at end of file";
        }
        throw std::runtime_error(oss.str());
    }

    std::string expectIdentifier(const std::string& message) {
        if (!check(TokenType::Identifier)) {
            error(message);
        }
        return advance().text;
    }

    double expectNumber(const std::string& message) {
        if (!check(TokenType::Number)) {
            error(message);
        }
        return advance().number;
    }

    std::string expectString(const std::string& message) {
        if (!check(TokenType::String)) {
            error(message);
        }
        return advance().text;
    }

    void expectSymbol(const std::string& sym) {
        if (!checkSymbol(sym)) {
            error("Expected symbol '" + sym + "'");
        }
        advance();
    }

    bool matchSymbol(const std::string& sym) {
        if (checkSymbol(sym)) {
            advance();
            return true;
        }
        return false;
    }

    void parseCamera(Scene& scene) {
        Camera& camera = scene.camera;
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected camera property");
            expectSymbol("=");
            if (key == "resolution") {
                parseResolution(camera);
            } else if (key == "position") {
                camera.position = parseVec3();
                expectSymbol(";");
            } else if (key == "rotation") {
                camera.rotation = parseVec3();
                expectSymbol(";");
            } else if (key == "fieldOfView") {
                camera.fov = static_cast<float>(expectNumber("Expected fieldOfView value"));
                expectSymbol(";");
            } else if (key == "maxDepth") {
                scene.maxDepth = static_cast<int>(expectNumber("Expected maxDepth value"));
                expectSymbol(";");
            } else if (key == "supersample") {
                scene.supersample = static_cast<int>(expectNumber("Expected supersample value"));
                expectSymbol(";");
            } else if (key == "adaptiveSampling") {
                scene.adaptiveSampling = static_cast<int>(expectNumber("Expected adaptiveSampling value")) != 0;
                expectSymbol(";");
            } else if (key == "adaptiveThreshold") {
                scene.adaptiveThreshold = static_cast<float>(expectNumber("Expected adaptiveThreshold value"));
                expectSymbol(";");
            } else {
                error("Unknown camera property: " + key);
            }
        }
    }

    void parseResolution(Camera& camera) {
        expectSymbol("{");
        int width = camera.width;
        int height = camera.height;
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected resolution property");
            expectSymbol("=");
            double value = expectNumber("Expected resolution value");
            expectSymbol(";");
            if (key == "width") {
                width = static_cast<int>(value);
            } else if (key == "height") {
                height = static_cast<int>(value);
            } else {
                error("Unknown resolution property: " + key);
            }
        }
        expectSymbol("}");
        expectSymbol(";");
        camera.width = width;
        camera.height = height;
    }

    Vec3 parseVec3() {
        expectSymbol("{");
        float x = 0.0f, y = 0.0f, z = 0.0f;
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected vector component");
            expectSymbol("=");
            double value = expectNumber("Expected vector component value");
            expectSymbol(";");
            if (key == "x") x = static_cast<float>(value);
            else if (key == "y") y = static_cast<float>(value);
            else if (key == "z") z = static_cast<float>(value);
            else error("Unknown vector component: " + key);
        }
        expectSymbol("}");
        return {x, y, z};
    }

    Color parseColor() {
        expectSymbol("{");
        float r = 0.0f, g = 0.0f, b = 0.0f;
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected color component");
            expectSymbol("=");
            double value = expectNumber("Expected color component value");
            expectSymbol(";");
            if (key == "r") r = static_cast<float>(value) / 255.0f;
            else if (key == "g") g = static_cast<float>(value) / 255.0f;
            else if (key == "b") b = static_cast<float>(value) / 255.0f;
            else error("Unknown color component: " + key);
        }
        expectSymbol("}");
        return {r, g, b};
    }

    struct TransformData {
        Vec3 position{0.0f, 0.0f, 0.0f};
        Vec3 rotation{0.0f, 0.0f, 0.0f};
        Vec3 scale{1.0f, 1.0f, 1.0f};
        Transform::Shear shear{};
        bool hasMatrix{false};
        Mat3 basis{Mat3::identity()};
        Vec3 translation{0.0f, 0.0f, 0.0f};
    };

    Transform::Shear parseShear() {
        Transform::Shear sh{};
        expectSymbol("{");
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected shear component");
            expectSymbol("=");
            double value = expectNumber("Expected shear value");
            expectSymbol(";");
            if (key == "xy") sh.xy = static_cast<float>(value);
            else if (key == "xz") sh.xz = static_cast<float>(value);
            else if (key == "yx") sh.yx = static_cast<float>(value);
            else if (key == "yz") sh.yz = static_cast<float>(value);
            else if (key == "zx") sh.zx = static_cast<float>(value);
            else if (key == "zy") sh.zy = static_cast<float>(value);
            else error("Unknown shear component: " + key);
        }
        expectSymbol("}");
        return sh;
    }

    void parseMatrix(Mat3& basis, Vec3& translation) {
        expectSymbol("{");
        float m[4][4] = {
            {1.0f, 0.0f, 0.0f, 0.0f},
            {0.0f, 1.0f, 0.0f, 0.0f},
            {0.0f, 0.0f, 1.0f, 0.0f},
            {0.0f, 0.0f, 0.0f, 1.0f}
        };
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected matrix component");
            expectSymbol("=");
            double value = expectNumber("Expected matrix value");
            expectSymbol(";");
            if (key.size() == 3 && key[0] == 'm' && std::isdigit(static_cast<unsigned char>(key[1])) && std::isdigit(static_cast<unsigned char>(key[2]))) {
                int r = key[1] - '0';
                int c = key[2] - '0';
                if (r >= 0 && r < 4 && c >= 0 && c < 4) {
                    m[r][c] = static_cast<float>(value);
                } else {
                    error("Invalid matrix index: " + key);
                }
            } else {
                error("Invalid matrix key: " + key);
            }
        }
        expectSymbol("}");
        basis = {{{m[0][0], m[0][1], m[0][2]}, {m[1][0], m[1][1], m[1][2]}, {m[2][0], m[2][1], m[2][2]}}};
        translation = {m[0][3], m[1][3], m[2][3]};
    }

    Transform buildTransform(const TransformData& data) {
        if (data.hasMatrix) {
            return Transform::fromMatrix(data.basis, data.translation);
        }
        return Transform::fromTRS(data.position, data.rotation, data.scale, data.shear);
    }

    Material parseMaterial() {
        Material material;
        std::string mat = expectString("Expected material string");
        if (mat == "F") {
            material.type = MaterialType::Flat;
        } else if (mat == "M") {
            material.type = MaterialType::Metal;
        } else if (mat == "D") {
            material.type = MaterialType::Dielectric;
        } else {
            error("Unknown material type: " + mat);
        }
        return material;
    }

    TextureInfo parseTexture() {
        TextureInfo tex;
        expectSymbol("{");
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected texture property");
            expectSymbol("=");
            if (key == "type") {
                std::string type = expectString("Expected texture type");
                if (type == "file") tex.type = TextureType::File;
                else if (type == "checker") tex.type = TextureType::Checker;
                else if (type == "perlin") tex.type = TextureType::Perlin;
                else if (type == "none") tex.type = TextureType::None;
                else error("Unknown texture type: " + type);
                expectSymbol(";");
            } else if (key == "path") {
                tex.path = expectString("Expected texture path");
                expectSymbol(";");
            } else if (key == "scale") {
                tex.scale = static_cast<float>(expectNumber("Expected texture scale"));
                expectSymbol(";");
            } else if (key == "colorA") {
                tex.colorA = parseColor();
                expectSymbol(";");
            } else if (key == "colorB") {
                tex.colorB = parseColor();
                expectSymbol(";");
            } else {
                error("Unknown texture property: " + key);
            }
        }
        expectSymbol("}");
        return tex;
    }

    NormalMapInfo parseNormalMap() {
        NormalMapInfo nm;
        expectSymbol("{");
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected normal map property");
            expectSymbol("=");
            if (key == "path") {
                nm.path = expectString("Expected normal map path");
                nm.enabled = true;
                expectSymbol(";");
            } else if (key == "strength") {
                nm.strength = static_cast<float>(expectNumber("Expected normal strength"));
                nm.enabled = true;
                expectSymbol(";");
            } else {
                error("Unknown normal map property: " + key);
            }
        }
        expectSymbol("}");
        return nm;
    }

    void parsePrimitives(Scene& scene) {
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected primitives section");
            expectSymbol("=");
            expectSymbol("(");
            if (key == "spheres") {
                parseSphereList(scene);
            } else if (key == "planes") {
                parsePlaneList(scene);
            } else if (key == "cylinders") {
                parseCylinderList(scene);
            } else if (key == "cones") {
                parseConeList(scene);
            } else if (key == "triangles") {
                parseTriangleList(scene);
            } else if (key == "objs") {
                parseObjList(scene);
            } else if (key == "torus") {
                parseTorusList(scene);
            } else if (key == "tanglecubes") {
                parseTanglecubeList(scene);
            } else if (key == "fractals") {
                parseFractalList(scene);
            } else if (key == "mobius") {
                parseMobiusList(scene);
            } else {
                error("Unknown primitives list: " + key);
            }
            expectSymbol(")");
            expectSymbol(";");
        }
    }

    void parseSphereList(Scene& scene) {
        while (!checkSymbol(")")) {
            if (matchSymbol(",")) {
                continue;
            }
            parseSphere(scene);
            matchSymbol(";");
        }
    }

    void parseSphere(Scene& scene) {
        expectSymbol("{");
        TransformData transformData;
        float r = 1.0f;
        Color color{1.0f, 1.0f, 1.0f};
        Material material;
        float reflection = 0.0f;
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected sphere property");
            expectSymbol("=");
            if (key == "x") {
                transformData.position.x = static_cast<float>(expectNumber("Expected x value"));
                expectSymbol(";");
            } else if (key == "y") {
                transformData.position.y = static_cast<float>(expectNumber("Expected y value"));
                expectSymbol(";");
            } else if (key == "z") {
                transformData.position.z = static_cast<float>(expectNumber("Expected z value"));
                expectSymbol(";");
            } else if (key == "position") {
                transformData.position = parseVec3();
                expectSymbol(";");
            } else if (key == "rotation") {
                transformData.rotation = parseVec3();
                expectSymbol(";");
            } else if (key == "scale") {
                transformData.scale = parseVec3();
                expectSymbol(";");
            } else if (key == "shear") {
                transformData.shear = parseShear();
                expectSymbol(";");
            } else if (key == "matrix") {
                parseMatrix(transformData.basis, transformData.translation);
                transformData.hasMatrix = true;
                expectSymbol(";");
            } else if (key == "r") {
                r = static_cast<float>(expectNumber("Expected radius"));
                expectSymbol(";");
            } else if (key == "color") {
                color = parseColor();
                expectSymbol(";");
            } else if (key == "mat") {
                material = parseMaterial();
                expectSymbol(";");
            } else if (key == "ref") {
                reflection = static_cast<float>(expectNumber("Expected reflection"));
                expectSymbol(";");
            } else if (key == "transparency") {
                material.transparency = static_cast<float>(expectNumber("Expected transparency"));
                expectSymbol(";");
            } else if (key == "refraction") {
                material.refractionIndex = static_cast<float>(expectNumber("Expected refraction"));
                expectSymbol(";");
            } else if (key == "specular") {
                material.specular = static_cast<float>(expectNumber("Expected specular"));
                expectSymbol(";");
            } else if (key == "shininess") {
                material.shininess = static_cast<float>(expectNumber("Expected shininess"));
                expectSymbol(";");
            } else if (key == "texture") {
                material.texture = parseTexture();
                expectSymbol(";");
            } else if (key == "normalMap") {
                material.normalMap = parseNormalMap();
                expectSymbol(";");
            } else {
                error("Unknown sphere property: " + key);
            }
        }
        expectSymbol("}");
        material.reflection = reflection;
        auto sphere = std::make_unique<Sphere>(Vec3{0.0f, 0.0f, 0.0f}, r, color, material);
        sphere->transform = buildTransform(transformData);
        scene.addPrimitive(std::move(sphere));
    }

    void parsePlaneList(Scene& scene) {
        while (!checkSymbol(")")) {
            if (matchSymbol(",")) {
                continue;
            }
            parsePlane(scene);
            matchSymbol(";");
        }
    }

    void parseCylinderList(Scene& scene) {
        while (!checkSymbol(")")) {
            if (matchSymbol(",")) {
                continue;
            }
            parseCylinder(scene);
            matchSymbol(";");
        }
    }

    void parseConeList(Scene& scene) {
        while (!checkSymbol(")")) {
            if (matchSymbol(",")) {
                continue;
            }
            parseCone(scene);
            matchSymbol(";");
        }
    }

    void parseTriangleList(Scene& scene) {
        while (!checkSymbol(")")) {
            if (matchSymbol(",")) {
                continue;
            }
            parseTriangle(scene);
            matchSymbol(";");
        }
    }

    void parseObjList(Scene& scene) {
        while (!checkSymbol(")")) {
            if (matchSymbol(",")) {
                continue;
            }
            parseObj(scene);
            matchSymbol(";");
        }
    }

    void parseTorusList(Scene& scene) {
        while (!checkSymbol(")")) {
            if (matchSymbol(",")) {
                continue;
            }
            parseTorus(scene);
            matchSymbol(";");
        }
    }

    void parseTanglecubeList(Scene& scene) {
        while (!checkSymbol(")")) {
            if (matchSymbol(",")) {
                continue;
            }
            parseTanglecube(scene);
            matchSymbol(";");
        }
    }

    void parseFractalList(Scene& scene) {
        while (!checkSymbol(")")) {
            if (matchSymbol(",")) {
                continue;
            }
            parseFractal(scene);
            matchSymbol(";");
        }
    }

    void parseMobiusList(Scene& scene) {
        while (!checkSymbol(")")) {
            if (matchSymbol(",")) {
                continue;
            }
            parseMobius(scene);
            matchSymbol(";");
        }
    }

    void parsePlane(Scene& scene) {
        expectSymbol("{");
        std::string axis;
        float position = 0.0f;
        TransformData transformData;
        Color color{1.0f, 1.0f, 1.0f};
        Material material;
        float reflection = 0.0f;
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected plane property");
            expectSymbol("=");
            if (key == "axis") {
                axis = expectString("Expected axis string");
                expectSymbol(";");
            } else if (key == "position") {
                position = static_cast<float>(expectNumber("Expected position value"));
                expectSymbol(";");
            } else if (key == "rotation") {
                transformData.rotation = parseVec3();
                expectSymbol(";");
            } else if (key == "scale") {
                transformData.scale = parseVec3();
                expectSymbol(";");
            } else if (key == "shear") {
                transformData.shear = parseShear();
                expectSymbol(";");
            } else if (key == "matrix") {
                parseMatrix(transformData.basis, transformData.translation);
                transformData.hasMatrix = true;
                expectSymbol(";");
            } else if (key == "color") {
                color = parseColor();
                expectSymbol(";");
            } else if (key == "mat") {
                material = parseMaterial();
                expectSymbol(";");
            } else if (key == "ref") {
                reflection = static_cast<float>(expectNumber("Expected reflection"));
                expectSymbol(";");
            } else if (key == "transparency") {
                material.transparency = static_cast<float>(expectNumber("Expected transparency"));
                expectSymbol(";");
            } else if (key == "refraction") {
                material.refractionIndex = static_cast<float>(expectNumber("Expected refraction"));
                expectSymbol(";");
            } else if (key == "specular") {
                material.specular = static_cast<float>(expectNumber("Expected specular"));
                expectSymbol(";");
            } else if (key == "shininess") {
                material.shininess = static_cast<float>(expectNumber("Expected shininess"));
                expectSymbol(";");
            } else if (key == "texture") {
                material.texture = parseTexture();
                expectSymbol(";");
            } else if (key == "normalMap") {
                material.normalMap = parseNormalMap();
                expectSymbol(";");
            } else {
                error("Unknown plane property: " + key);
            }
        }
        expectSymbol("}");
        material.reflection = reflection;
        Vec3 normal{0.0f, 1.0f, 0.0f};
        if (axis == "X") normal = {1.0f, 0.0f, 0.0f};
        else if (axis == "Y") normal = {0.0f, 1.0f, 0.0f};
        else if (axis == "Z") normal = {0.0f, 0.0f, 1.0f};
        else error("Invalid plane axis: " + axis);
        auto plane = std::make_unique<Plane>(normal, 0.0f, color, material);
        if (!transformData.hasMatrix) {
            transformData.position = normal * position;
        }
        plane->transform = buildTransform(transformData);
        scene.addPrimitive(std::move(plane));
    }

    void parseCylinder(Scene& scene) {
        expectSymbol("{");
        TransformData transformData;
        float radius = 1.0f;
        float height = 1.0f;
        Color color{1.0f, 1.0f, 1.0f};
        Material material;
        float reflection = 0.0f;
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected cylinder property");
            expectSymbol("=");
            if (key == "position") {
                transformData.position = parseVec3();
                expectSymbol(";");
            } else if (key == "rotation") {
                transformData.rotation = parseVec3();
                expectSymbol(";");
            } else if (key == "scale") {
                transformData.scale = parseVec3();
                expectSymbol(";");
            } else if (key == "shear") {
                transformData.shear = parseShear();
                expectSymbol(";");
            } else if (key == "matrix") {
                parseMatrix(transformData.basis, transformData.translation);
                transformData.hasMatrix = true;
                expectSymbol(";");
            } else if (key == "radius") {
                radius = static_cast<float>(expectNumber("Expected radius"));
                expectSymbol(";");
            } else if (key == "height") {
                height = static_cast<float>(expectNumber("Expected height"));
                expectSymbol(";");
            } else if (key == "color") {
                color = parseColor();
                expectSymbol(";");
            } else if (key == "mat") {
                material = parseMaterial();
                expectSymbol(";");
            } else if (key == "ref") {
                reflection = static_cast<float>(expectNumber("Expected reflection"));
                expectSymbol(";");
            } else if (key == "transparency") {
                material.transparency = static_cast<float>(expectNumber("Expected transparency"));
                expectSymbol(";");
            } else if (key == "refraction") {
                material.refractionIndex = static_cast<float>(expectNumber("Expected refraction"));
                expectSymbol(";");
            } else if (key == "specular") {
                material.specular = static_cast<float>(expectNumber("Expected specular"));
                expectSymbol(";");
            } else if (key == "shininess") {
                material.shininess = static_cast<float>(expectNumber("Expected shininess"));
                expectSymbol(";");
            } else if (key == "texture") {
                material.texture = parseTexture();
                expectSymbol(";");
            } else if (key == "normalMap") {
                material.normalMap = parseNormalMap();
                expectSymbol(";");
            } else {
                error("Unknown cylinder property: " + key);
            }
        }
        expectSymbol("}");
        material.reflection = reflection;
        auto cylinder = std::make_unique<Cylinder>(radius, height, color, material);
        cylinder->transform = buildTransform(transformData);
        scene.addPrimitive(std::move(cylinder));
    }

    void parseCone(Scene& scene) {
        expectSymbol("{");
        TransformData transformData;
        float radius = 1.0f;
        float height = 1.0f;
        Color color{1.0f, 1.0f, 1.0f};
        Material material;
        float reflection = 0.0f;
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected cone property");
            expectSymbol("=");
            if (key == "position") {
                transformData.position = parseVec3();
                expectSymbol(";");
            } else if (key == "rotation") {
                transformData.rotation = parseVec3();
                expectSymbol(";");
            } else if (key == "scale") {
                transformData.scale = parseVec3();
                expectSymbol(";");
            } else if (key == "shear") {
                transformData.shear = parseShear();
                expectSymbol(";");
            } else if (key == "matrix") {
                parseMatrix(transformData.basis, transformData.translation);
                transformData.hasMatrix = true;
                expectSymbol(";");
            } else if (key == "radius") {
                radius = static_cast<float>(expectNumber("Expected radius"));
                expectSymbol(";");
            } else if (key == "height") {
                height = static_cast<float>(expectNumber("Expected height"));
                expectSymbol(";");
            } else if (key == "color") {
                color = parseColor();
                expectSymbol(";");
            } else if (key == "mat") {
                material = parseMaterial();
                expectSymbol(";");
            } else if (key == "ref") {
                reflection = static_cast<float>(expectNumber("Expected reflection"));
                expectSymbol(";");
            } else if (key == "transparency") {
                material.transparency = static_cast<float>(expectNumber("Expected transparency"));
                expectSymbol(";");
            } else if (key == "refraction") {
                material.refractionIndex = static_cast<float>(expectNumber("Expected refraction"));
                expectSymbol(";");
            } else if (key == "specular") {
                material.specular = static_cast<float>(expectNumber("Expected specular"));
                expectSymbol(";");
            } else if (key == "shininess") {
                material.shininess = static_cast<float>(expectNumber("Expected shininess"));
                expectSymbol(";");
            } else if (key == "texture") {
                material.texture = parseTexture();
                expectSymbol(";");
            } else if (key == "normalMap") {
                material.normalMap = parseNormalMap();
                expectSymbol(";");
            } else {
                error("Unknown cone property: " + key);
            }
        }
        expectSymbol("}");
        material.reflection = reflection;
        auto cone = std::make_unique<Cone>(radius, height, color, material);
        cone->transform = buildTransform(transformData);
        scene.addPrimitive(std::move(cone));
    }

    void parseTriangle(Scene& scene) {
        expectSymbol("{");
        Vertex a, b, c;
        Color color{1.0f, 1.0f, 1.0f};
        Material material;
        float reflection = 0.0f;
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected triangle property");
            expectSymbol("=");
            if (key == "a") {
                a.position = parseVec3();
                expectSymbol(";");
            } else if (key == "b") {
                b.position = parseVec3();
                expectSymbol(";");
            } else if (key == "c") {
                c.position = parseVec3();
                expectSymbol(";");
            } else if (key == "na") {
                a.normal = parseVec3();
                a.hasNormal = true;
                expectSymbol(";");
            } else if (key == "nb") {
                b.normal = parseVec3();
                b.hasNormal = true;
                expectSymbol(";");
            } else if (key == "nc") {
                c.normal = parseVec3();
                c.hasNormal = true;
                expectSymbol(";");
            } else if (key == "uva") {
                a.uv = parseVec3();
                a.hasUV = true;
                expectSymbol(";");
            } else if (key == "uvb") {
                b.uv = parseVec3();
                b.hasUV = true;
                expectSymbol(";");
            } else if (key == "uvc") {
                c.uv = parseVec3();
                c.hasUV = true;
                expectSymbol(";");
            } else if (key == "color") {
                color = parseColor();
                expectSymbol(";");
            } else if (key == "mat") {
                material = parseMaterial();
                expectSymbol(";");
            } else if (key == "ref") {
                reflection = static_cast<float>(expectNumber("Expected reflection"));
                expectSymbol(";");
            } else if (key == "transparency") {
                material.transparency = static_cast<float>(expectNumber("Expected transparency"));
                expectSymbol(";");
            } else if (key == "refraction") {
                material.refractionIndex = static_cast<float>(expectNumber("Expected refraction"));
                expectSymbol(";");
            } else if (key == "specular") {
                material.specular = static_cast<float>(expectNumber("Expected specular"));
                expectSymbol(";");
            } else if (key == "shininess") {
                material.shininess = static_cast<float>(expectNumber("Expected shininess"));
                expectSymbol(";");
            } else if (key == "texture") {
                material.texture = parseTexture();
                expectSymbol(";");
            } else if (key == "normalMap") {
                material.normalMap = parseNormalMap();
                expectSymbol(";");
            } else {
                error("Unknown triangle property: " + key);
            }
        }
        expectSymbol("}");
        material.reflection = reflection;
        scene.addPrimitive(std::make_unique<Triangle>(a, b, c, color, material));
    }

    void parseObj(Scene& scene) {
        expectSymbol("{");
        TransformData transformData;
        std::string path;
        Color color{1.0f, 1.0f, 1.0f};
        Material material;
        float reflection = 0.0f;
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected obj property");
            expectSymbol("=");
            if (key == "path") {
                path = expectString("Expected obj path");
                expectSymbol(";");
            } else if (key == "position") {
                transformData.position = parseVec3();
                expectSymbol(";");
            } else if (key == "rotation") {
                transformData.rotation = parseVec3();
                expectSymbol(";");
            } else if (key == "scale") {
                transformData.scale = parseVec3();
                expectSymbol(";");
            } else if (key == "shear") {
                transformData.shear = parseShear();
                expectSymbol(";");
            } else if (key == "matrix") {
                parseMatrix(transformData.basis, transformData.translation);
                transformData.hasMatrix = true;
                expectSymbol(";");
            } else if (key == "color") {
                color = parseColor();
                expectSymbol(";");
            } else if (key == "mat") {
                material = parseMaterial();
                expectSymbol(";");
            } else if (key == "ref") {
                reflection = static_cast<float>(expectNumber("Expected reflection"));
                expectSymbol(";");
            } else if (key == "transparency") {
                material.transparency = static_cast<float>(expectNumber("Expected transparency"));
                expectSymbol(";");
            } else if (key == "refraction") {
                material.refractionIndex = static_cast<float>(expectNumber("Expected refraction"));
                expectSymbol(";");
            } else if (key == "specular") {
                material.specular = static_cast<float>(expectNumber("Expected specular"));
                expectSymbol(";");
            } else if (key == "shininess") {
                material.shininess = static_cast<float>(expectNumber("Expected shininess"));
                expectSymbol(";");
            } else if (key == "texture") {
                material.texture = parseTexture();
                expectSymbol(";");
            } else if (key == "normalMap") {
                material.normalMap = parseNormalMap();
                expectSymbol(";");
            } else {
                error("Unknown obj property: " + key);
            }
        }
        expectSymbol("}");
        material.reflection = reflection;
        OBJLoader loader;
        Mesh mesh = loader.load(path, color, material);
        auto meshPtr = std::make_unique<Mesh>(std::move(mesh));
        meshPtr->transform = buildTransform(transformData);
        scene.addPrimitive(std::move(meshPtr));
    }

    void parseTorus(Scene& scene) {
        expectSymbol("{");
        TransformData transformData;
        float major = 1.0f;
        float minor = 0.25f;
        Color color{1.0f, 1.0f, 1.0f};
        Material material;
        float reflection = 0.0f;
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected torus property");
            expectSymbol("=");
            if (key == "position") {
                transformData.position = parseVec3();
                expectSymbol(";");
            } else if (key == "rotation") {
                transformData.rotation = parseVec3();
                expectSymbol(";");
            } else if (key == "scale") {
                transformData.scale = parseVec3();
                expectSymbol(";");
            } else if (key == "shear") {
                transformData.shear = parseShear();
                expectSymbol(";");
            } else if (key == "matrix") {
                parseMatrix(transformData.basis, transformData.translation);
                transformData.hasMatrix = true;
                expectSymbol(";");
            } else if (key == "major") {
                major = static_cast<float>(expectNumber("Expected major"));
                expectSymbol(";");
            } else if (key == "minor") {
                minor = static_cast<float>(expectNumber("Expected minor"));
                expectSymbol(";");
            } else if (key == "color") {
                color = parseColor();
                expectSymbol(";");
            } else if (key == "mat") {
                material = parseMaterial();
                expectSymbol(";");
            } else if (key == "ref") {
                reflection = static_cast<float>(expectNumber("Expected reflection"));
                expectSymbol(";");
            } else if (key == "transparency") {
                material.transparency = static_cast<float>(expectNumber("Expected transparency"));
                expectSymbol(";");
            } else if (key == "refraction") {
                material.refractionIndex = static_cast<float>(expectNumber("Expected refraction"));
                expectSymbol(";");
            } else if (key == "specular") {
                material.specular = static_cast<float>(expectNumber("Expected specular"));
                expectSymbol(";");
            } else if (key == "shininess") {
                material.shininess = static_cast<float>(expectNumber("Expected shininess"));
                expectSymbol(";");
            } else if (key == "texture") {
                material.texture = parseTexture();
                expectSymbol(";");
            } else if (key == "normalMap") {
                material.normalMap = parseNormalMap();
                expectSymbol(";");
            } else {
                error("Unknown torus property: " + key);
            }
        }
        expectSymbol("}");
        material.reflection = reflection;
        auto torus = std::make_unique<SDFPrimitive>(SDFType::Torus, Vec3{major, minor, 0.0f}, 8, color, material);
        torus->transform = buildTransform(transformData);
        scene.addPrimitive(std::move(torus));
    }

    void parseTanglecube(Scene& scene) {
        expectSymbol("{");
        TransformData transformData;
        float scale = 1.0f;
        Color color{1.0f, 1.0f, 1.0f};
        Material material;
        float reflection = 0.0f;
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected tanglecube property");
            expectSymbol("=");
            if (key == "position") {
                transformData.position = parseVec3();
                expectSymbol(";");
            } else if (key == "rotation") {
                transformData.rotation = parseVec3();
                expectSymbol(";");
            } else if (key == "scale") {
                transformData.scale = parseVec3();
                expectSymbol(";");
            } else if (key == "shear") {
                transformData.shear = parseShear();
                expectSymbol(";");
            } else if (key == "matrix") {
                parseMatrix(transformData.basis, transformData.translation);
                transformData.hasMatrix = true;
                expectSymbol(";");
            } else if (key == "size") {
                scale = static_cast<float>(expectNumber("Expected size"));
                expectSymbol(";");
            } else if (key == "color") {
                color = parseColor();
                expectSymbol(";");
            } else if (key == "mat") {
                material = parseMaterial();
                expectSymbol(";");
            } else if (key == "ref") {
                reflection = static_cast<float>(expectNumber("Expected reflection"));
                expectSymbol(";");
            } else if (key == "transparency") {
                material.transparency = static_cast<float>(expectNumber("Expected transparency"));
                expectSymbol(";");
            } else if (key == "refraction") {
                material.refractionIndex = static_cast<float>(expectNumber("Expected refraction"));
                expectSymbol(";");
            } else if (key == "specular") {
                material.specular = static_cast<float>(expectNumber("Expected specular"));
                expectSymbol(";");
            } else if (key == "shininess") {
                material.shininess = static_cast<float>(expectNumber("Expected shininess"));
                expectSymbol(";");
            } else if (key == "texture") {
                material.texture = parseTexture();
                expectSymbol(";");
            } else if (key == "normalMap") {
                material.normalMap = parseNormalMap();
                expectSymbol(";");
            } else {
                error("Unknown tanglecube property: " + key);
            }
        }
        expectSymbol("}");
        material.reflection = reflection;
        auto tangle = std::make_unique<SDFPrimitive>(SDFType::Tanglecube, Vec3{scale, 0.0f, 0.0f}, 8, color, material);
        tangle->transform = buildTransform(transformData);
        scene.addPrimitive(std::move(tangle));
    }

    void parseFractal(Scene& scene) {
        expectSymbol("{");
        TransformData transformData;
        float power = 8.0f;
        int iterations = 8;
        Color color{1.0f, 1.0f, 1.0f};
        Material material;
        float reflection = 0.0f;
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected fractal property");
            expectSymbol("=");
            if (key == "position") {
                transformData.position = parseVec3();
                expectSymbol(";");
            } else if (key == "rotation") {
                transformData.rotation = parseVec3();
                expectSymbol(";");
            } else if (key == "scale") {
                transformData.scale = parseVec3();
                expectSymbol(";");
            } else if (key == "shear") {
                transformData.shear = parseShear();
                expectSymbol(";");
            } else if (key == "matrix") {
                parseMatrix(transformData.basis, transformData.translation);
                transformData.hasMatrix = true;
                expectSymbol(";");
            } else if (key == "power") {
                power = static_cast<float>(expectNumber("Expected power"));
                expectSymbol(";");
            } else if (key == "iterations") {
                iterations = static_cast<int>(expectNumber("Expected iterations"));
                expectSymbol(";");
            } else if (key == "color") {
                color = parseColor();
                expectSymbol(";");
            } else if (key == "mat") {
                material = parseMaterial();
                expectSymbol(";");
            } else if (key == "ref") {
                reflection = static_cast<float>(expectNumber("Expected reflection"));
                expectSymbol(";");
            } else {
                error("Unknown fractal property: " + key);
            }
        }
        expectSymbol("}");
        material.reflection = reflection;
        auto fractal = std::make_unique<SDFPrimitive>(SDFType::Mandelbulb, Vec3{power, 0.0f, 0.0f}, iterations, color, material);
        fractal->transform = buildTransform(transformData);
        scene.addPrimitive(std::move(fractal));
    }

    void parseMobius(Scene& scene) {
        expectSymbol("{");
        TransformData transformData;
        float radius = 1.0f;
        float thickness = 0.1f;
        Color color{1.0f, 1.0f, 1.0f};
        Material material;
        float reflection = 0.0f;
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected mobius property");
            expectSymbol("=");
            if (key == "position") {
                transformData.position = parseVec3();
                expectSymbol(";");
            } else if (key == "rotation") {
                transformData.rotation = parseVec3();
                expectSymbol(";");
            } else if (key == "scale") {
                transformData.scale = parseVec3();
                expectSymbol(";");
            } else if (key == "shear") {
                transformData.shear = parseShear();
                expectSymbol(";");
            } else if (key == "matrix") {
                parseMatrix(transformData.basis, transformData.translation);
                transformData.hasMatrix = true;
                expectSymbol(";");
            } else if (key == "radius") {
                radius = static_cast<float>(expectNumber("Expected radius"));
                expectSymbol(";");
            } else if (key == "thickness") {
                thickness = static_cast<float>(expectNumber("Expected thickness"));
                expectSymbol(";");
            } else if (key == "color") {
                color = parseColor();
                expectSymbol(";");
            } else if (key == "mat") {
                material = parseMaterial();
                expectSymbol(";");
            } else if (key == "ref") {
                reflection = static_cast<float>(expectNumber("Expected reflection"));
                expectSymbol(";");
            } else {
                error("Unknown mobius property: " + key);
            }
        }
        expectSymbol("}");
        material.reflection = reflection;
        auto mobius = std::make_unique<SDFPrimitive>(SDFType::Mobius, Vec3{radius, thickness, 0.0f}, 8, color, material);
        mobius->transform = buildTransform(transformData);
        scene.addPrimitive(std::move(mobius));
    }

    void parseLights(Scene& scene) {
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected light property");
            expectSymbol("=");
            if (key == "ambient") {
                scene.ambient = static_cast<float>(expectNumber("Expected ambient value"));
                expectSymbol(";");
            } else if (key == "diffuse") {
                scene.diffuse = static_cast<float>(expectNumber("Expected diffuse value"));
                expectSymbol(";");
            } else if (key == "specular") {
                scene.specular = static_cast<float>(expectNumber("Expected specular value"));
                expectSymbol(";");
            } else if (key == "aoStrength") {
                scene.aoStrength = static_cast<float>(expectNumber("Expected aoStrength value"));
                expectSymbol(";");
            } else if (key == "aoSamples") {
                scene.aoSamples = static_cast<int>(expectNumber("Expected aoSamples value"));
                expectSymbol(";");
            } else if (key == "point") {
                expectSymbol("(");
                parsePointLights(scene);
                expectSymbol(")");
                expectSymbol(";");
            } else if (key == "directional") {
                expectSymbol("(");
                parseDirectionalLights(scene);
                expectSymbol(")");
                expectSymbol(";");
            } else {
                error("Unknown light property: " + key);
            }
        }
    }

    void parsePointLights(Scene& scene) {
        while (!checkSymbol(")")) {
            if (matchSymbol(",")) {
                continue;
            }
            expectSymbol("{");
            Vec3 pos{0.0f, 0.0f, 0.0f};
            Color color{1.0f, 1.0f, 1.0f};
            float intensity = 1.0f;
            while (!checkSymbol("}")) {
                std::string key = expectIdentifier("Expected point light property");
                expectSymbol("=");
                if (key == "x" || key == "y" || key == "z") {
                    double val = expectNumber("Expected light position value");
                    expectSymbol(";");
                    if (key == "x") pos.x = static_cast<float>(val);
                    if (key == "y") pos.y = static_cast<float>(val);
                    if (key == "z") pos.z = static_cast<float>(val);
                } else if (key == "position") {
                    pos = parseVec3();
                    expectSymbol(";");
                } else if (key == "color") {
                    color = parseColor();
                    expectSymbol(";");
                } else if (key == "intensity") {
                    intensity = static_cast<float>(expectNumber("Expected intensity"));
                    expectSymbol(";");
                } else {
                    error("Unknown point light property: " + key);
                }
            }
            expectSymbol("}");
            scene.lights.push_back({LightType::Point, pos, {0.0f, -1.0f, 0.0f}, color, intensity});
            matchSymbol(";");
        }
    }

    void parseDirectionalLights(Scene& scene) {
        while (!checkSymbol(")")) {
            if (matchSymbol(",")) {
                continue;
            }
            expectSymbol("{");
            Vec3 dir{0.0f, -1.0f, 0.0f};
            Color color{1.0f, 1.0f, 1.0f};
            float intensity = 1.0f;
            while (!checkSymbol("}")) {
                std::string key = expectIdentifier("Expected directional light property");
                expectSymbol("=");
                if (key == "x" || key == "y" || key == "z") {
                    double val = expectNumber("Expected light direction value");
                    expectSymbol(";");
                    if (key == "x") dir.x = static_cast<float>(val);
                    if (key == "y") dir.y = static_cast<float>(val);
                    if (key == "z") dir.z = static_cast<float>(val);
                } else if (key == "direction") {
                    dir = parseVec3();
                    expectSymbol(";");
                } else if (key == "color") {
                    color = parseColor();
                    expectSymbol(";");
                } else if (key == "intensity") {
                    intensity = static_cast<float>(expectNumber("Expected intensity"));
                    expectSymbol(";");
                } else {
                    error("Unknown directional light property: " + key);
                }
            }
            expectSymbol("}");
            scene.lights.push_back({LightType::Directional, {0.0f, 0.0f, 0.0f}, dir.normalized(), color, intensity});
            matchSymbol(";");
        }
    }

    void parseKeys(Scene& scene) {
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected key binding name");
            expectSymbol("=");
            std::string value = expectString("Expected key binding value");
            matchSymbol(";");
            if (key == "up") {
                scene.keys.up = value;
            } else if (key == "down") {
                scene.keys.down = value;
            } else if (key == "left") {
                scene.keys.left = value;
            } else if (key == "right") {
                scene.keys.right = value;
            } else {
                error("Unknown key binding: " + key);
            }
        }
    }
};

} // namespace

Scene SceneLoader::loadFromFile(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Failed to open scene file: " + path);
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();

    Lexer lexer(buffer.str());
    std::vector<Token> tokens;
    while (true) {
        Token t = lexer.next();
        tokens.push_back(t);
        if (t.type == TokenType::End) break;
    }

    Parser parser(std::move(tokens));
    return parser.parseScene();
}
