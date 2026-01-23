#include <iostream>

#include <SFML/Graphics.hpp>

#include "Image.hpp"
#include "Renderer.hpp"
#include "SceneLoader.hpp"

namespace {

void unpack(uint32_t packed, sf::Uint8& r, sf::Uint8& g, sf::Uint8& b, sf::Uint8& a) {
    r = static_cast<sf::Uint8>(packed & 0xFFu);
    g = static_cast<sf::Uint8>((packed >> 8) & 0xFFu);
    b = static_cast<sf::Uint8>((packed >> 16) & 0xFFu);
    a = static_cast<sf::Uint8>((packed >> 24) & 0xFFu);
}

} // namespace

int main(int argc, char** argv) {
    try {
        std::string scenePath = (argc > 1) ? argv[1] : "scenes/example.scene";
        SceneLoader loader;
        Scene scene = loader.loadFromFile(scenePath);

        int width = scene.camera.width;
        int height = scene.camera.height;

        Renderer renderer(scene, width, height, 16);
        renderer.start();

        sf::RenderWindow window(sf::VideoMode(width, height), "Raytracer", sf::Style::Close);
        window.setFramerateLimit(60);

        sf::Texture texture;
        texture.create(static_cast<unsigned int>(width), static_cast<unsigned int>(height));
        sf::Sprite sprite(texture);

        std::vector<sf::Uint8> frameBuffer(static_cast<size_t>(width) * static_cast<size_t>(height) * 4);

        bool saved = false;
        float lastTitleProgress = -1.0f;

        while (window.isOpen()) {
            sf::Event event;
            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    renderer.stop();
                    window.close();
                }
            }

            const auto* pixels = renderer.getPixels();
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

            float prog = renderer.progress();
            if (prog - lastTitleProgress > 0.02f || prog >= 1.0f) {
                int percent = static_cast<int>(prog * 100.0f + 0.5f);
                window.setTitle("Raytracer - " + std::to_string(percent) + "%");
                lastTitleProgress = prog;
            }

            if (renderer.isDone() && !saved) {
                if (ImageWriter::savePNG("output.png", pixels, width, height)) {
                    std::cout << "Saved output.png\n";
                }
                if (ImageWriter::savePPM("output.ppm", pixels, width, height)) {
                    std::cout << "Saved output.ppm\n";
                }
                saved = true;
            }
        }

        renderer.join();

        if (renderer.isDone() && !saved) {
            ImageWriter::savePNG("output.png", renderer.getPixels(), width, height);
            ImageWriter::savePPM("output.ppm", renderer.getPixels(), width, height);
        }

        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
}
