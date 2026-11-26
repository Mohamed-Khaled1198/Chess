#pragma once

#include <SFML/Graphics.hpp>
#include <memory>

#include "Menu.h"
#include "GUI.h"

namespace chess {

class App {
public:
    App();
    void run();

private:
    sf::RenderWindow window_;
    sf::Font font_;
    Menu menu_;
    std::unique_ptr<GUI> gui_;

    void processEvents();
    void update(float dt);
    void render();
    void updateViewport(unsigned int width, unsigned int height);
    bool loadFont();
};

} // namespace chess
