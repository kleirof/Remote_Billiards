#pragma once
#include <Windows.h>
#include <Xinput.h>
#include <thread>
#include <chrono>

#pragma comment(lib, "Xinput.lib")

class ControllerInput {
private:
    bool running = true;

    const double delayMs = 10.0;
    const float rightStickSpeed = 220.0f;
    const float rightStickDeadzone = 0.0f;
    const float diagonalThreshold = 1.5f;

    float accumulatedRightDy = 0.0f;

    void preciseDelay(double ms);
    void sendKey(WORD key, bool down);
    void sendLeftClick(bool down);
    void sendRightClick(bool down);

public:
    void run(bool debug = false);
    void stop();
};
