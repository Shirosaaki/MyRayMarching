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
#include "Plane.hpp"
#include "Sphere.hpp"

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

    Material parseMaterial() {
        Material material;
        std::string mat = expectString("Expected material string");
        if (mat == "F") {
            material.type = MaterialType::Flat;
        } else if (mat == "M") {
            material.type = MaterialType::Metal;
        } else {
            error("Unknown material type: " + mat);
        }
        return material;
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
        float x = 0.0f, y = 0.0f, z = 0.0f, r = 1.0f;
        Color color{1.0f, 1.0f, 1.0f};
        Material material;
        float reflection = 0.0f;
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected sphere property");
            expectSymbol("=");
            if (key == "x") {
                x = static_cast<float>(expectNumber("Expected x value"));
                expectSymbol(";");
            } else if (key == "y") {
                y = static_cast<float>(expectNumber("Expected y value"));
                expectSymbol(";");
            } else if (key == "z") {
                z = static_cast<float>(expectNumber("Expected z value"));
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
            } else {
                error("Unknown sphere property: " + key);
            }
        }
        expectSymbol("}");
        material.reflection = reflection;
        scene.addPrimitive(std::make_unique<Sphere>(Vec3{x, y, z}, r, color, material));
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

    void parsePlane(Scene& scene) {
        expectSymbol("{");
        std::string axis;
        float position = 0.0f;
        Vec3 rotation{0.0f, 0.0f, 0.0f};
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
                rotation = parseVec3();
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

        normal = rotateEuler(normal, rotation).normalized();

        scene.addPrimitive(std::make_unique<Plane>(normal, position, color, material));
    }

    void parseCylinder(Scene& scene) {
        expectSymbol("{");
        Vec3 position{0.0f, 0.0f, 0.0f};
        Vec3 rotation{0.0f, 0.0f, 0.0f};
        float radius = 1.0f;
        float height = 1.0f;
        Color color{1.0f, 1.0f, 1.0f};
        Material material;
        float reflection = 0.0f;
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected cylinder property");
            expectSymbol("=");
            if (key == "position") {
                position = parseVec3();
                expectSymbol(";");
            } else if (key == "rotation") {
                rotation = parseVec3();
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
            } else {
                error("Unknown cylinder property: " + key);
            }
        }
        expectSymbol("}");
        material.reflection = reflection;
        scene.addPrimitive(std::make_unique<Cylinder>(position, rotation, radius, height, color, material));
    }

    void parseCone(Scene& scene) {
        expectSymbol("{");
        Vec3 position{0.0f, 0.0f, 0.0f};
        Vec3 rotation{0.0f, 0.0f, 0.0f};
        float radius = 1.0f;
        float height = 1.0f;
        Color color{1.0f, 1.0f, 1.0f};
        Material material;
        float reflection = 0.0f;
        while (!checkSymbol("}")) {
            std::string key = expectIdentifier("Expected cone property");
            expectSymbol("=");
            if (key == "position") {
                position = parseVec3();
                expectSymbol(";");
            } else if (key == "rotation") {
                rotation = parseVec3();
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
            } else {
                error("Unknown cone property: " + key);
            }
        }
        expectSymbol("}");
        material.reflection = reflection;
        scene.addPrimitive(std::make_unique<Cone>(position, rotation, radius, height, color, material));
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
            Vec3 pos = parseVec3();
            scene.lights.push_back({LightType::Point, pos, {0.0f, -1.0f, 0.0f}});
            matchSymbol(";");
        }
    }

    void parseDirectionalLights(Scene& scene) {
        while (!checkSymbol(")")) {
            if (matchSymbol(",")) {
                continue;
            }
            Vec3 dir = parseVec3();
            scene.lights.push_back({LightType::Directional, {0.0f, 0.0f, 0.0f}, dir.normalized()});
            matchSymbol(";");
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
