#include <iostream>
#include <thread>
#include "TouchPadServer.h"
#include "ControllerInput.h"

int main() {
    TouchPadServer server;
    ControllerInput controller;

    std::thread udpThread([&server]() { server.start(); });
    std::thread controllerThread([&controller]() { controller.run(true); });

    udpThread.detach();
    controllerThread.detach();

    std::cout << "Server and controller running. Press Enter to stop...\n";
    std::cin.get();

    server.stop();
    controller.stop();
    return 0;
}
