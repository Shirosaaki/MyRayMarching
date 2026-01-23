#include <chrono>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <unordered_map>

#include <SFML/Graphics.hpp>

#include "Image.hpp"
#include "Math.hpp"
#include "Renderer.hpp"
#include "SceneLoader.hpp"

namespace {

void unpack(uint32_t packed, sf::Uint8& r, sf::Uint8& g, sf::Uint8& b, sf::Uint8& a) {
    r = static_cast<sf::Uint8>(packed & 0xFFu);
    g = static_cast<sf::Uint8>((packed >> 8) & 0xFFu);
    b = static_cast<sf::Uint8>((packed >> 16) & 0xFFu);
    a = static_cast<sf::Uint8>((packed >> 24) & 0xFFu);
}

std::string toLower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

sf::Keyboard::Key keyFromString(const std::string& key) {
    std::string k = toLower(key);
    if (k == "up") return sf::Keyboard::Up;
    if (k == "down") return sf::Keyboard::Down;
    if (k == "left") return sf::Keyboard::Left;
    if (k == "right") return sf::Keyboard::Right;
    if (k.size() == 1 && k[0] >= 'a' && k[0] <= 'z') {
        return static_cast<sf::Keyboard::Key>(sf::Keyboard::A + (k[0] - 'a'));
    }
    return sf::Keyboard::Unknown;
}

} // namespace

int main(int argc, char** argv) {
    try {
        std::string scenePath = (argc > 1) ? argv[1] : "scenes/example.scene";
        SceneLoader loader;
        Scene scene = loader.loadFromFile(scenePath);

        int width = scene.camera.width;
        int height = scene.camera.height;

        std::unique_ptr<Renderer> renderer = std::make_unique<Renderer>(scene, width, height, 16);
        renderer->setPreview(true);
        renderer->start();
        bool previewPhase = true;

        sf::RenderWindow window(sf::VideoMode(width, height), "Raytracer", sf::Style::Close);
        window.setFramerateLimit(60);

        sf::Texture texture;
        texture.create(static_cast<unsigned int>(width), static_cast<unsigned int>(height));
        sf::Sprite sprite(texture);

        std::vector<sf::Uint8> frameBuffer(static_cast<size_t>(width) * static_cast<size_t>(height) * 4);

        bool saved = false;
        float lastTitleProgress = -1.0f;

        auto lastWrite = std::filesystem::last_write_time(scenePath);
        auto lastCheck = std::chrono::steady_clock::now();

        auto rebuildRenderer = [&]() {
            renderer->stop();
            renderer->join();
            renderer = std::make_unique<Renderer>(scene, width, height, 16);
            renderer->setPreview(true);
            renderer->start();
            previewPhase = true;
            saved = false;
            lastTitleProgress = -1.0f;
        };

        auto reloadScene = [&]() {
            renderer->stop();
            renderer->join();

            scene = loader.loadFromFile(scenePath);
            width = scene.camera.width;
            height = scene.camera.height;

            renderer = std::make_unique<Renderer>(scene, width, height, 16);
            renderer->setPreview(true);
            renderer->start();
            previewPhase = true;
            saved = false;
            lastTitleProgress = -1.0f;

            window.create(sf::VideoMode(width, height), "Raytracer", sf::Style::Close);
            window.setFramerateLimit(60);
            texture.create(static_cast<unsigned int>(width), static_cast<unsigned int>(height));
            sprite.setTexture(texture, true);
            frameBuffer.assign(static_cast<size_t>(width) * static_cast<size_t>(height) * 4, 0);
        };

        sf::Clock clock;

        bool dragging = false;
        sf::Vector2i lastMousePos;
        float mouseSensitivity = 0.2f; // degrees per pixel

        while (window.isOpen()) {
            sf::Event event;
            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    renderer->stop();
                    window.close();
                }
                if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                    dragging = true;
                    lastMousePos = sf::Mouse::getPosition(window);
                }
                if (event.type == sf::Event::MouseButtonReleased && event.mouseButton.button == sf::Mouse::Left) {
                    dragging = false;
                }
            }

            float dt = clock.restart().asSeconds();
            bool moved = false;
            bool rotated = false;
            sf::Keyboard::Key upKey = keyFromString(scene.keys.up);
            sf::Keyboard::Key downKey = keyFromString(scene.keys.down);
            sf::Keyboard::Key leftKey = keyFromString(scene.keys.left);
            sf::Keyboard::Key rightKey = keyFromString(scene.keys.right);

            Vec3 forward = rotateEuler(Vec3{0.0f, 1.0f, 0.0f}, scene.camera.rotation).normalized();
            Vec3 right = rotateEuler(Vec3{0.0f, 0.0f, 1.0f}, scene.camera.rotation).normalized();
            float speed = 25.0f;
            if (upKey != sf::Keyboard::Unknown && sf::Keyboard::isKeyPressed(upKey)) {
                scene.camera.position += forward * (speed * dt);
                moved = true;
            }
            if (downKey != sf::Keyboard::Unknown && sf::Keyboard::isKeyPressed(downKey)) {
                scene.camera.position -= forward * (speed * dt);
                moved = true;
            }
            if (leftKey != sf::Keyboard::Unknown && sf::Keyboard::isKeyPressed(leftKey)) {
                scene.camera.rotation += right * (speed * dt);
                rotated = true;
            }
            if (rightKey != sf::Keyboard::Unknown && sf::Keyboard::isKeyPressed(rightKey)) {
                scene.camera.rotation -= right * (speed * dt);
                rotated = true;
            }

            // Mouse look
            if (dragging) {
                sf::Vector2i mousePos = sf::Mouse::getPosition(window);
                sf::Vector2i delta = mousePos - lastMousePos;
                lastMousePos = mousePos;
                if (delta.x != 0 || delta.y != 0) {
                    scene.camera.rotation.y += delta.x * mouseSensitivity;
                    scene.camera.rotation.x -= delta.y * mouseSensitivity;
                    // Clamp pitch (x) to [-89, 89] degrees
                    if (scene.camera.rotation.x > 89.0f) scene.camera.rotation.x = 89.0f;
                    if (scene.camera.rotation.x < -89.0f) scene.camera.rotation.x = -89.0f;
                    rotated = true;
                }
            }

            if (moved || rotated) {
                rebuildRenderer();
            }

            const auto* pixels = renderer->getPixels();
            for (int y = 0; y < height; ++y) {
                for (int x = 0; x < width; ++x) {
                    size_t idx = static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x);
                    uint32_t packed = pixels[idx].load(std::memory_order_relaxed);
                    sf::Uint8 r, g, b, a;
                    unpack(packed, r, g, b, a);
                    size_t outIdx = idx * 4;
                    frameBuffer[outIdx + 0] = r;
                    frameBuffer[outIdx + 1] = g;
                    frameBuffer[outIdx + 2] = b;
                    frameBuffer[outIdx + 3] = a;
                }
            }

            texture.update(frameBuffer.data());
            window.clear();
            window.draw(sprite);
            window.display();

            float prog = renderer->progress();
            if (prog - lastTitleProgress > 0.02f || prog >= 1.0f) {
                int percent = static_cast<int>(prog * 100.0f + 0.5f);
                std::string phase = previewPhase ? " (preview)" : "";
                window.setTitle("Raytracer - " + std::to_string(percent) + "%" + phase);
                lastTitleProgress = prog;
            }

            if (renderer->isDone()) {
                if (previewPhase) {
                    renderer->join();
                    renderer->setPreview(false);
                    renderer->start();
                    previewPhase = false;
                    saved = false;
                    lastTitleProgress = -1.0f;
                } else if (!saved) {
                    if (ImageWriter::savePNG("output.png", pixels, width, height)) {
                        std::cout << "Saved output.png\n";
                    }
                    if (ImageWriter::savePPM("output.ppm", pixels, width, height)) {
                        std::cout << "Saved output.ppm\n";
                    }
                    saved = true;
                }
            }

            auto now = std::chrono::steady_clock::now();
            if (now - lastCheck > std::chrono::milliseconds(500)) {
                lastCheck = now;
                auto currentWrite = std::filesystem::last_write_time(scenePath);
                if (currentWrite != lastWrite) {
                    lastWrite = currentWrite;
                    reloadScene();
                }
            }
        }

        renderer->join();

        if (renderer->isDone() && !saved && !previewPhase) {
            ImageWriter::savePNG("output.png", renderer->getPixels(), width, height);
            ImageWriter::savePPM("output.ppm", renderer->getPixels(), width, height);
        }

        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
}
