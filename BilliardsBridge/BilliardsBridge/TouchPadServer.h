#pragma once
#include <WinSock2.h>
#include <Windows.h>
#include <string>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <chrono>
#include <cmath>

#pragma comment(lib, "ws2_32.lib")

class TouchPadServer {
private:
    class TouchEvent {
    public:
        enum class Type { DOWN, MOVE, UP };
        Type type;
        float x;
        float y;

        void applyToSystem();
    };

    SOCKET serverSocket;
    bool running;

    std::queue<TouchEvent> eventQueue;
    std::mutex queueMutex;
    std::condition_variable queueCV;

    const int port = 8888;
    const int bufferSize = 1024;

    void processTouchQueue();
    void enqueueTouchEvent(const TouchEvent& event);
    void processBinaryData(const char* data, int length);
    std::string getHostName();

public:
    TouchPadServer();
    ~TouchPadServer();

    void start();
    void stop();
};
