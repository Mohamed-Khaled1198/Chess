#pragma once

#include "Piece.h"
#include <string>

namespace chess {

class Player {
public:
    Player(const std::string& name, Color color, bool isHuman);

    std::string getName() const;
    Color getColor() const;
    bool isHuman() const;

private:
    std::string name_;
    Color color_;
    bool isHuman_;
};

} // namespace chess
