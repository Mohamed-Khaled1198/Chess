#include "ChessTimer.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace chess {

ChessTimer::ChessTimer(float initialTimeSeconds)
    : timeRemaining_(std::max(0.0f, initialTimeSeconds))
    , initialTime_(std::max(0.0f, initialTimeSeconds))
    , running_(false)
{
}

void ChessTimer::start() {
    running_ = true;
}

void ChessTimer::stop() {
    running_ = false;
}

void ChessTimer::update(float deltaSeconds) {
    if (!running_ || deltaSeconds <= 0.0f) {
        return;
    }
    timeRemaining_ = std::max(0.0f, timeRemaining_ - deltaSeconds);
    if (timeRemaining_ <= 0.0f) {
        running_ = false;
    }
}

float ChessTimer::getTimeRemaining() const {
    return timeRemaining_;
}

float ChessTimer::getInitialTime() const {
    return initialTime_;
}

bool ChessTimer::isRunning() const {
    return running_;
}

bool ChessTimer::isExpired() const {
    return initialTime_ > 0.0f && timeRemaining_ <= 0.0f;
}

void ChessTimer::reset(float initialTimeSeconds) {
    initialTime_ = std::max(0.0f, initialTimeSeconds);
    timeRemaining_ = initialTime_;
    running_ = false;
}

void ChessTimer::setTimeRemaining(float seconds) {
    timeRemaining_ = std::max(0.0f, seconds);
}

std::string ChessTimer::getFormattedTime() const {
    if (initialTime_ <= 0.0f) {
        return "--:--";
    }
    int totalSeconds = static_cast<int>(timeRemaining_ + 0.999f);
    if (timeRemaining_ <= 0.0f) {
        totalSeconds = 0;
    }
    int minutes = totalSeconds / 60;
    int seconds = totalSeconds % 60;

    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(2) << minutes
        << ":" << std::setfill('0') << std::setw(2) << seconds;
    return oss.str();
}

} // namespace chess
