#pragma once

#include <string>

namespace chess {

class ChessTimer {
public:
    explicit ChessTimer(float initialTimeSeconds = 600.0f);

    void start();
    void stop();
    void update(float deltaSeconds);

    float getTimeRemaining() const;
    float getInitialTime() const;
    bool isRunning() const;
    bool isExpired() const;

    void reset(float initialTimeSeconds);
    void setTimeRemaining(float seconds);
    std::string getFormattedTime() const;

private:
    float timeRemaining_;
    float initialTime_;
    bool running_ = false;
};

} // namespace chess
