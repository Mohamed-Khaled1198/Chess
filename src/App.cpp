#include "App.h"

#include <iostream>
#include <string>
#include <vector>

namespace chess {

App::App()
    : window_(sf::VideoMode(960, 800), "Chess", sf::Style::Default)
    , font_()
    , menu_(window_, font_)
    , gui_(nullptr)
{
    window_.setFramerateLimit(60);
    updateViewport(960, 800);

    if (!loadFont()) {
        std::cerr << "ERROR: Could not load any font file. Exiting." << std::endl;
        window_.close();
        return;
    }

    menu_.refresh();
}

bool App::loadFont() {
    std::vector<std::string> fontPaths = {
        "assets/fonts/arial.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/tahoma.ttf"
    };

    for (const auto& path : fontPaths) {
        if (font_.loadFromFile(path)) {
            return true;
        }
    }

    return false;
}

void App::run() {
    if (!window_.isOpen()) return;

    sf::Clock clock;
    while (window_.isOpen()) {
        float dt = clock.restart().asSeconds();
        processEvents();
        update(dt);
        render();
    }
}

void App::processEvents() {
    sf::Event event;
    while (window_.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window_.close();
            return;
        }

        if (event.type == sf::Event::Resized) {
            updateViewport(event.size.width, event.size.height);
            continue;
        }

        if (menu_.getState() == MenuState::InGame) {
            if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
                gui_.reset();
                menu_.setState(MenuState::MainMenu);
                continue;
            }

            if (gui_) {
                gui_->handleEvent(event);
                if (gui_->shouldReturnToMenu()) {
                    gui_.reset();
                    menu_.setState(MenuState::MainMenu);
                    continue;
                }
            }
        } else {
            menu_.handleEvent(event);
        }
    }

    if (menu_.consumeStartGame()) {
        GameSettings settings = menu_.getSettings();
        gui_ = std::make_unique<GUI>(window_, font_, settings);
        menu_.setState(MenuState::InGame);
    }

    if (menu_.shouldQuit()) {
        window_.close();
    }
}

void App::update(float dt) {
    if (menu_.getState() == MenuState::InGame && gui_) {
        gui_->update(dt);

        if (gui_->isGameOver()) {
            menu_.setGameOverMessage(gui_->getGameOverMessage());
            menu_.setState(MenuState::GameOver);
            gui_.reset();
        }
    }
}

void App::updateViewport(unsigned int width, unsigned int height) {
    if (width == 0 || height == 0) return;

    constexpr float targetWidth = 960.0f;
    constexpr float targetHeight = 800.0f;
    constexpr float targetAspect = targetWidth / targetHeight;
    float windowAspect = static_cast<float>(width) / static_cast<float>(height);

    sf::View view(sf::FloatRect(0.0f, 0.0f, targetWidth, targetHeight));
    if (windowAspect > targetAspect) {
        float vpWidth = targetAspect / windowAspect;
        view.setViewport(sf::FloatRect((1.0f - vpWidth) / 2.0f, 0.0f, vpWidth, 1.0f));
    } else {
        float vpHeight = windowAspect / targetAspect;
        view.setViewport(sf::FloatRect(0.0f, (1.0f - vpHeight) / 2.0f, 1.0f, vpHeight));
    }
    window_.setView(view);
}

void App::render() {
    window_.clear(sf::Color(30, 30, 35));

    if (menu_.getState() == MenuState::InGame && gui_) {
        gui_->draw();
    } else {
        menu_.draw();
    }

    window_.display();
}

} // namespace chess
