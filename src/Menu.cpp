#include "Menu.h"

#include <algorithm>

namespace chess {

Menu::Menu(sf::RenderWindow& window, sf::Font& font)
    : window_(window)
    , font_(font)
    , state_(MenuState::MainMenu)
    , settings_()
    , startGame_(false)
    , quit_(false)
    , gameOverMessage_("")
{
    initMainMenu();
    initSettings();
    initGameOver();
}

void Menu::refresh() {
    initMainMenu();
    initSettings();
    initGameOver();
}

Menu::Button Menu::createButton(const std::string& text, sf::Vector2f pos, sf::Vector2f size,
                                 std::function<void()> callback) {
    Button btn;
    btn.shape.setSize(size);
    btn.shape.setPosition(pos);
    btn.shape.setFillColor(sf::Color(70, 70, 70));
    btn.shape.setOutlineColor(sf::Color(150, 150, 150));
    btn.shape.setOutlineThickness(2.0f);
    btn.hovered = false;
    btn.onClick = std::move(callback);

    btn.label.setFont(font_);
    btn.label.setCharacterSize(20);
    btn.label.setFillColor(sf::Color::White);
    btn.label.setString(text);
    sf::FloatRect bounds = btn.label.getLocalBounds();
    btn.label.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
    btn.label.setPosition(pos.x + size.x / 2.0f, pos.y + size.y / 2.0f);

    return btn;
}

void Menu::initMainMenu() {
    mainMenuButtons_.clear();

    float centerX = 960.0f / 2.0f;
    float btnW = 300.0f;
    float btnH = 50.0f;
    float startY = 280.0f;
    float gap = 70.0f;

    mainMenuButtons_.push_back(createButton("Play vs AI", {centerX - btnW / 2.0f, startY}, {btnW, btnH}, [this]() {
        settings_.mode = GameMode::PlayerVsAI;
        startGame_ = true;
    }));

    mainMenuButtons_.push_back(createButton("Play vs Player", {centerX - btnW / 2.0f, startY + gap}, {btnW, btnH}, [this]() {
        settings_.mode = GameMode::PlayerVsPlayer;
        startGame_ = true;
    }));

    mainMenuButtons_.push_back(createButton("Settings", {centerX - btnW / 2.0f, startY + gap * 2}, {btnW, btnH}, [this]() {
        initSettings(); // Refresh settings display
        state_ = MenuState::Settings;
    }));

    mainMenuButtons_.push_back(createButton("Quit", {centerX - btnW / 2.0f, startY + gap * 3}, {btnW, btnH}, [this]() {
        quit_ = true;
    }));
}

void Menu::initSettings() {
    settingsButtons_.clear();

    float centerX = 960.0f / 2.0f;
    float btnW = 300.0f;
    float btnH = 45.0f;
    float startY = 220.0f;
    float gap = 60.0f;

    // Difficulty selector
    auto difficultyName = [this]() -> std::string {
        switch (settings_.aiDifficultyLevel) {
            case 0: return "Easy";
            case 1: return "Medium";
            case 2: return "Hard";
            default: return "Medium";
        }
    };

    settingsButtons_.push_back(createButton("Difficulty: " + difficultyName(),
        {centerX - btnW / 2.0f, startY}, {btnW, btnH}, [this]() {
        settings_.aiDifficultyLevel = (settings_.aiDifficultyLevel + 1) % 3;
        initSettings(); // Rebuild to update label
    }));

    // Timer setting
    auto timerName = [this]() -> std::string {
        if (settings_.timerMinutes <= 0) return "No Timer";
        int mins = static_cast<int>(settings_.timerMinutes);
        return std::to_string(mins) + " min";
    };

    settingsButtons_.push_back(createButton("Timer: " + timerName(),
        {centerX - btnW / 2.0f, startY + gap}, {btnW, btnH}, [this]() {
        // Cycle through timer options: 1, 3, 5, 10, 15, 30, 0 (unlimited)
        const float options[] = {1, 3, 5, 10, 15, 30, 0};
        int count = 7;
        int current = -1;
        for (int i = 0; i < count; ++i) {
            if (static_cast<int>(settings_.timerMinutes) == static_cast<int>(options[i])) {
                current = i;
                break;
            }
        }
        settings_.timerMinutes = options[(current + 1) % count];
        initSettings();
    }));

    // Show legal moves toggle
    settingsButtons_.push_back(createButton(
        std::string("Show Legal Moves: ") + (settings_.showLegalMoves ? "ON" : "OFF"),
        {centerX - btnW / 2.0f, startY + gap * 2}, {btnW, btnH}, [this]() {
        settings_.showLegalMoves = !settings_.showLegalMoves;
        initSettings();
    }));

    // Player color
    settingsButtons_.push_back(createButton(
        std::string("Play as: ") + (settings_.playerColorIndex == 0 ? "White" : "Black"),
        {centerX - btnW / 2.0f, startY + gap * 3}, {btnW, btnH}, [this]() {
        settings_.playerColorIndex = 1 - settings_.playerColorIndex;
        initSettings();
    }));

    // Back button
    settingsButtons_.push_back(createButton("Back",
        {centerX - btnW / 2.0f, startY + gap * 4 + 20.0f}, {btnW, btnH}, [this]() {
        state_ = MenuState::MainMenu;
    }));
}

void Menu::initGameOver() {
    gameOverButtons_.clear();

    float centerX = 960.0f / 2.0f;
    float btnW = 250.0f;
    float btnH = 50.0f;
    float startY = 450.0f;
    float gap = 70.0f;

    gameOverButtons_.push_back(createButton("New Game",
        {centerX - btnW / 2.0f, startY}, {btnW, btnH}, [this]() {
        state_ = MenuState::MainMenu;
    }));

    gameOverButtons_.push_back(createButton("Quit",
        {centerX - btnW / 2.0f, startY + gap}, {btnW, btnH}, [this]() {
        quit_ = true;
    }));
}

void Menu::draw() {
    switch (state_) {
        case MenuState::MainMenu:
            drawMainMenu();
            break;
        case MenuState::Settings:
            drawSettings();
            break;
        case MenuState::GameOver:
            drawGameOver();
            break;
        case MenuState::InGame:
            // GUI handles drawing
            break;
    }
}

void Menu::drawMainMenu() {
    // Background
    sf::RectangleShape bg(sf::Vector2f(960.0f, 800.0f));
    bg.setFillColor(sf::Color(30, 30, 35));
    window_.draw(bg);

    // Title
    sf::Text title;
    title.setFont(font_);
    title.setCharacterSize(60);
    title.setFillColor(sf::Color(240, 220, 180));
    title.setString("Chess");
    title.setStyle(sf::Text::Bold);
    sf::FloatRect bounds = title.getLocalBounds();
    title.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
    title.setPosition(960.0f / 2.0f, 150.0f);
    window_.draw(title);

    // Subtitle
    sf::Text subtitle;
    subtitle.setFont(font_);
    subtitle.setCharacterSize(18);
    subtitle.setFillColor(sf::Color(160, 160, 160));
    subtitle.setString("SFML Chess Application");
    sf::FloatRect subBounds = subtitle.getLocalBounds();
    subtitle.setOrigin(subBounds.left + subBounds.width / 2.0f, subBounds.top + subBounds.height / 2.0f);
    subtitle.setPosition(960.0f / 2.0f, 210.0f);
    window_.draw(subtitle);

    drawButtons(mainMenuButtons_);
}

void Menu::drawSettings() {
    // Background
    sf::RectangleShape bg(sf::Vector2f(960.0f, 800.0f));
    bg.setFillColor(sf::Color(30, 30, 35));
    window_.draw(bg);

    // Title
    sf::Text title;
    title.setFont(font_);
    title.setCharacterSize(42);
    title.setFillColor(sf::Color(240, 220, 180));
    title.setString("Settings");
    title.setStyle(sf::Text::Bold);
    sf::FloatRect bounds = title.getLocalBounds();
    title.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
    title.setPosition(960.0f / 2.0f, 140.0f);
    window_.draw(title);

    drawButtons(settingsButtons_);
}

void Menu::drawGameOver() {
    // Background
    sf::RectangleShape bg(sf::Vector2f(960.0f, 800.0f));
    bg.setFillColor(sf::Color(30, 30, 35));
    window_.draw(bg);

    // Title
    sf::Text title;
    title.setFont(font_);
    title.setCharacterSize(48);
    title.setFillColor(sf::Color(240, 220, 180));
    title.setString("Game Over");
    title.setStyle(sf::Text::Bold);
    sf::FloatRect bounds = title.getLocalBounds();
    title.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
    title.setPosition(960.0f / 2.0f, 200.0f);
    window_.draw(title);

    // Game over message
    sf::Text msg;
    msg.setFont(font_);
    msg.setCharacterSize(28);
    msg.setFillColor(sf::Color::White);
    msg.setString(gameOverMessage_);
    sf::FloatRect msgBounds = msg.getLocalBounds();
    msg.setOrigin(msgBounds.left + msgBounds.width / 2.0f, msgBounds.top + msgBounds.height / 2.0f);
    msg.setPosition(960.0f / 2.0f, 330.0f);
    window_.draw(msg);

    drawButtons(gameOverButtons_);
}

void Menu::updateButtonHover(std::vector<Button>& buttons, sf::Vector2f mousePos) {
    for (auto& btn : buttons) {
        sf::FloatRect rect = btn.shape.getGlobalBounds();
        btn.hovered = rect.contains(mousePos);
    }
}

void Menu::handleButtonClick(std::vector<Button>& buttons, sf::Vector2f mousePos) {
    for (auto& btn : buttons) {
        sf::FloatRect rect = btn.shape.getGlobalBounds();
        if (rect.contains(mousePos)) {
            if (btn.onClick) {
                btn.onClick();
            }
            break;
        }
    }
}

void Menu::drawButtons(std::vector<Button>& buttons) {
    for (auto& btn : buttons) {
        if (btn.hovered) {
            btn.shape.setFillColor(sf::Color(100, 100, 100));
            btn.shape.setOutlineColor(sf::Color(240, 220, 180));
        } else {
            btn.shape.setFillColor(sf::Color(70, 70, 70));
            btn.shape.setOutlineColor(sf::Color(150, 150, 150));
        }
        window_.draw(btn.shape);
        window_.draw(btn.label);
    }
}

void Menu::handleEvent(const sf::Event& event) {
    sf::Vector2f mousePos = window_.mapPixelToCoords(sf::Mouse::getPosition(window_));

    if (event.type == sf::Event::MouseMoved) {
        switch (state_) {
            case MenuState::MainMenu:
                updateButtonHover(mainMenuButtons_, mousePos);
                break;
            case MenuState::Settings:
                updateButtonHover(settingsButtons_, mousePos);
                break;
            case MenuState::GameOver:
                updateButtonHover(gameOverButtons_, mousePos);
                break;
            default:
                break;
        }
    }

    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        switch (state_) {
            case MenuState::MainMenu:
                handleButtonClick(mainMenuButtons_, mousePos);
                break;
            case MenuState::Settings:
                handleButtonClick(settingsButtons_, mousePos);
                break;
            case MenuState::GameOver:
                handleButtonClick(gameOverButtons_, mousePos);
                break;
            default:
                break;
        }
    }
}

MenuState Menu::getState() const {
    return state_;
}

void Menu::setState(MenuState state) {
    state_ = state;
    if (state == MenuState::GameOver) {
        initGameOver();
    }
}

GameSettings Menu::getSettings() const {
    return settings_;
}

bool Menu::shouldStartGame() const {
    return startGame_;
}

bool Menu::consumeStartGame() {
    bool val = startGame_;
    startGame_ = false;
    return val;
}

bool Menu::shouldQuit() const {
    return quit_;
}

void Menu::setGameOverMessage(const std::string& msg) {
    gameOverMessage_ = msg;
    initGameOver();
}

} // namespace chess
