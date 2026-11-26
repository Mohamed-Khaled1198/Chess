#include "Player.h"

namespace chess {

Player::Player(const std::string& name, Color color, bool isHuman)
    : name_(name), color_(color), isHuman_(isHuman) {}

std::string Player::getName() const { return name_; }
Color Player::getColor() const { return color_; }
bool Player::isHuman() const { return isHuman_; }

} // namespace chess
