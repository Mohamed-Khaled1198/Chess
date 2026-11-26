#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include <functional>

namespace chess {

enum class Color;

enum class MenuState { MainMenu, Settings, InGame, GameOver };
enum class GameMode { PlayerVsPlayer, PlayerVsAI };

struct GameSettings {
    GameMode mode = GameMode::PlayerVsAI;
    int aiDifficultyLevel = 1; // 0=Easy, 1=Medium, 2=Hard
    float timerMinutes = 10.0f;
    bool showLegalMoves = true;
    int playerColorIndex = 0; // 0=White, 1=Black
};

class Menu {
public:
    Menu(sf::RenderWindow& window, sf::Font& font);

    void refresh();
    void draw();
    void handleEvent(const sf::Event& event);

    MenuState getState() const;
    void setState(MenuState state);

    GameSettings getSettings() const;
    bool shouldStartGame() const;
    bool consumeStartGame();
    bool shouldQuit() const;
    void setGameOverMessage(const std::string& msg);

private:
    struct Button {
        sf::RectangleShape shape;
        sf::Text label;
        bool hovered = false;
        std::function<void()> onClick;
    };

    sf::RenderWindow& window_;
    sf::Font& font_;
    MenuState state_;
    GameSettings settings_;
    bool startGame_;
    bool quit_;
    std::string gameOverMessage_;

    // Main menu buttons
    std::vector<Button> mainMenuButtons_;
    // Settings buttons/controls
    std::vector<Button> settingsButtons_;
    // Game over buttons
    std::vector<Button> gameOverButtons_;

    void initMainMenu();
    void initSettings();
    void initGameOver();
    void drawMainMenu();
    void drawSettings();
    void drawGameOver();

    Button createButton(const std::string& text, sf::Vector2f pos, sf::Vector2f size, std::function<void()> callback);
    void updateButtonHover(std::vector<Button>& buttons, sf::Vector2f mousePos);
    void handleButtonClick(std::vector<Button>& buttons, sf::Vector2f mousePos);
    void drawButtons(std::vector<Button>& buttons);
};

} // namespace chess
