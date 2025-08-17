#include "ControllerInput.h"

void ControllerInput::preciseDelay(double ms) {
    auto start = std::chrono::high_resolution_clock::now();
    while (true) {
        auto now = std::chrono::high_resolution_clock::now();
        double elapsed = std::chrono::duration<double, std::milli>(now - start).count();
        if (elapsed >= ms) break;
        std::this_thread::yield();
    }
}

void ControllerInput::sendKey(WORD key, bool down) {
    INPUT input = { 0 };
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = key;
    input.ki.dwFlags = down ? 0 : KEYEVENTF_KEYUP;
    SendInput(1, &input, sizeof(INPUT));
}

void ControllerInput::sendLeftClick(bool down) {
    INPUT input = { 0 };
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
    SendInput(1, &input, sizeof(INPUT));
}

void ControllerInput::sendRightClick(bool down) {
    INPUT input = { 0 };
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = down ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP;
    SendInput(1, &input, sizeof(INPUT));
}

void ControllerInput::run(bool debug) {
    XINPUT_STATE state;
    bool yWas = false, xWas = false, bWas = false;
    bool aWas = false, leftStickWas = false;
    bool rtWas = false, rbWas = false;
    bool ltWas = false, lbWas = false;

    int rtCounter = 0;

    const WORD digits[4] = { '1', '2', '3', '4' };

    while (running) {
        if (XInputGetState(0, &state) != ERROR_SUCCESS) {
            Sleep(20);
            continue;
        }

        bool aPressed = state.Gamepad.wButtons & XINPUT_GAMEPAD_A;
        bool yPressed = state.Gamepad.wButtons & XINPUT_GAMEPAD_Y;
        bool xPressed = state.Gamepad.wButtons & XINPUT_GAMEPAD_X;
        bool bPressed = state.Gamepad.wButtons & XINPUT_GAMEPAD_B;
        bool rbPressed = state.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER;
        bool rtPressed = state.Gamepad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
        bool leftStickPressed = state.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_THUMB;
        bool lbPressed = state.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER;
        bool ltPressed = state.Gamepad.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD;

        if (yPressed != yWas) sendKey('S', yPressed);
        if (bPressed != bWas) sendKey('B', bPressed);
        if (aPressed != aWas) sendLeftClick(aPressed);
        if (leftStickPressed != leftStickWas) sendKey('E', leftStickPressed);
        if (xPressed != xWas) sendRightClick(xPressed);
        if (rbPressed != rbWas) sendKey('V', rbPressed);
        if (ltPressed != ltWas) sendKey('R', ltPressed);
        if (lbPressed != lbWas) sendKey('M', lbPressed);

        if (rtPressed && !rtWas) {
            sendKey(digits[rtCounter], true);
            sendKey(digits[rtCounter], false);
            rtCounter = (rtCounter + 1) % 4;
        }

        float rx = state.Gamepad.sThumbRX / 32767.0f;
        if (fabsf(rx) > rightStickDeadzone) {
            float adj = (fabsf(rx) - rightStickDeadzone) / (1.0f - rightStickDeadzone);
            float speed = adj * rightStickSpeed * (rx > 0 ? 1 : -1);
            accumulatedRightDy += speed;
            if (fabsf(accumulatedRightDy) >= diagonalThreshold) {
                INPUT input = { 0 };
                input.type = INPUT_MOUSE;
                input.mi.dy = (LONG)(-accumulatedRightDy);
                input.mi.dwFlags = MOUSEEVENTF_MOVE;
                SendInput(1, &input, sizeof(INPUT));
                accumulatedRightDy = 0.0f;
            }
        }

        yWas = yPressed;
        xWas = xPressed;
        bWas = bPressed;
        aWas = aPressed;
        leftStickWas = leftStickPressed;
        rtWas = rtPressed;
        rbWas = rbPressed;
        ltWas = ltPressed;
        lbWas = lbPressed;

        preciseDelay(delayMs);
    }
}

void ControllerInput::stop() { running = false; }
