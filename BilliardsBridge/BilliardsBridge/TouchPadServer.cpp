#include "TouchPadServer.h"
#include <ws2tcpip.h>
#include <iostream>

void TouchPadServer::TouchEvent::applyToSystem() {
	INPUT input = { 0 };
	input.type = INPUT_MOUSE;

	switch (type) {
	case Type::MOVE:
		input.mi.dx = static_cast<LONG>(x);
		input.mi.dy = static_cast<LONG>(y);
		input.mi.dwFlags = MOUSEEVENTF_MOVE;
		break;
	case Type::DOWN:
		input.mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
		break;
	case Type::UP:
		input.mi.dwFlags = MOUSEEVENTF_LEFTUP;
		break;
	}
	SendInput(1, &input, sizeof(INPUT));
}

TouchPadServer::TouchPadServer() : serverSocket(INVALID_SOCKET), running(false) {
	WSADATA wsaData;
	if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
		std::cerr << "WSAStartup failed\n";
		exit(1);
	}
}

TouchPadServer::~TouchPadServer() {
	stop();
	WSACleanup();
}

void TouchPadServer::processTouchQueue() {
	std::queue<TouchEvent> predictionQueue;
	double velocity_x = 0.0, velocity_y = 0.0;

	const double MICRO_THRESHOLD = 2.0;
	const double MID_THRESHOLD = 25.0;
	const double MAX_STEP = 8.0;
	const double PREDICT_FACTOR = 1.2;
	const double VELOCITY_DECAY_PER_SEC = 8.0;

	double micro_accum_x = 0.0, micro_accum_y = 0.0;

	auto lastTime = std::chrono::high_resolution_clock::now();

	while (running) {
		std::lock_guard<std::mutex> lock(queueMutex);
		while (!eventQueue.empty()) {
			auto event = eventQueue.front();
			eventQueue.pop();

			if (event.type == TouchEvent::Type::MOVE) {
				double absX = fabs(event.x);
				double absY = fabs(event.y);

				if (absX < MICRO_THRESHOLD && absY < MICRO_THRESHOLD) {
					micro_accum_x += event.x;
					micro_accum_y += event.y;
				}
				else if (absX < MID_THRESHOLD && absY < MID_THRESHOLD) {
					INPUT input = { 0 };
					input.type = INPUT_MOUSE;
					input.mi.dx = static_cast<LONG>(event.x);
					input.mi.dy = static_cast<LONG>(event.y);
					input.mi.dwFlags = MOUSEEVENTF_MOVE;
					SendInput(1, &input, sizeof(INPUT));
				}
				else {
					velocity_x = velocity_x * 0.7 + event.x * 0.3;
					velocity_y = velocity_y * 0.7 + event.y * 0.3;
					predictionQueue.push(event);
				}
			}
			else {
				event.applyToSystem();
				predictionQueue = std::queue<TouchEvent>();
				velocity_x = velocity_y = 0.0;
				micro_accum_x = micro_accum_y = 0.0;
			}
		}

		auto now = std::chrono::high_resolution_clock::now();
		double deltaTime = std::chrono::duration<double>(now - lastTime).count();
		lastTime = now;

		if (!predictionQueue.empty()) {
			double decayFactor = exp(-VELOCITY_DECAY_PER_SEC * deltaTime);
			velocity_x *= decayFactor;
			velocity_y *= decayFactor;

			double predict_dx = velocity_x * PREDICT_FACTOR * deltaTime * 100;
			double predict_dy = velocity_y * PREDICT_FACTOR * deltaTime * 100;

			double abs_dx = fabs(predict_dx);
			double abs_dy = fabs(predict_dy);

			if (abs_dx < MICRO_THRESHOLD && abs_dy < MICRO_THRESHOLD) {
				micro_accum_x += predict_dx;
				micro_accum_y += predict_dy;
			}
			else {
				predict_dx = (predict_dx < -MAX_STEP) ? -MAX_STEP : ((predict_dx > MAX_STEP) ? MAX_STEP : predict_dx);
				predict_dy = (predict_dy < -MAX_STEP) ? -MAX_STEP : ((predict_dy > MAX_STEP) ? MAX_STEP : predict_dy);

				INPUT input = { 0 };
				input.type = INPUT_MOUSE;
				input.mi.dx = static_cast<LONG>(predict_dx);
				input.mi.dy = static_cast<LONG>(predict_dy);
				input.mi.dwFlags = MOUSEEVENTF_MOVE;
				SendInput(1, &input, sizeof(INPUT));
			}

			if (fabs(velocity_x) < 0.01 && fabs(velocity_y) < 0.01) {
				predictionQueue = std::queue<TouchEvent>();
				velocity_x = velocity_y = 0.0;
			}
		}

		if (fabs(micro_accum_x) >= 1.0 || fabs(micro_accum_y) >= 1.0) {
			LONG move_x = static_cast<LONG>(micro_accum_x);
			LONG move_y = static_cast<LONG>(micro_accum_y);

			INPUT input = { 0 };
			input.type = INPUT_MOUSE;
			input.mi.dx = move_x;
			input.mi.dy = move_y;
			input.mi.dwFlags = MOUSEEVENTF_MOVE;
			SendInput(1, &input, sizeof(INPUT));

			micro_accum_x -= move_x;
			micro_accum_y -= move_y;
		}

		std::this_thread::yield();
	}
}


void TouchPadServer::enqueueTouchEvent(const TouchEvent& event) {
	{
		std::lock_guard<std::mutex> lock(queueMutex);
		eventQueue.push(event);
	}
	queueCV.notify_one();
}

void TouchPadServer::processBinaryData(const char* data, int length) {
	if (length != 9) return;

	TouchEvent event;
	unsigned char action = data[0];
	float x, y;
	memcpy(&x, data + 1, sizeof(float));
	memcpy(&y, data + 5, sizeof(float));

	switch (action) {
	case 1: event.type = TouchEvent::Type::MOVE; break;
	case 2: event.type = TouchEvent::Type::DOWN; break;
	case 3: event.type = TouchEvent::Type::UP; break;
	default: return;
	}

	event.x = x;
	event.y = y;
	enqueueTouchEvent(event);
}

std::string TouchPadServer::getHostName() {
	char hostName[256];
	if (gethostname(hostName, sizeof(hostName)) == 0)
		return std::string(hostName);
	return "UnknownPC";
}

void TouchPadServer::start() {
	serverSocket = socket(AF_INET, SOCK_DGRAM, 0);
	if (serverSocket == INVALID_SOCKET) return;

	sockaddr_in serverAddr = {};
	serverAddr.sin_family = AF_INET;
	serverAddr.sin_addr.s_addr = INADDR_ANY;
	serverAddr.sin_port = htons(port);

	if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
		closesocket(serverSocket);
		return;
	}

	running = true;
	std::thread(&TouchPadServer::processTouchQueue, this).detach();

	char buffer[1024];
	sockaddr_in clientAddr;
	int addrLen = sizeof(clientAddr);

	while (running) {
		int bytesReceived = recvfrom(serverSocket, buffer, bufferSize, 0,
			(sockaddr*)&clientAddr, &addrLen);

		if (bytesReceived > 0) {
			std::string msg(buffer, bytesReceived);
			if (msg == "DISCOVER_TOUCHPAD_SERVER") {
				char ipStr[INET_ADDRSTRLEN];
				inet_ntop(AF_INET, &clientAddr.sin_addr, ipStr, sizeof(ipStr));
				std::string response = "TOUCHPAD_SERVER_RESPONSE:" + getHostName();
				sendto(serverSocket, response.c_str(), (int)response.size(), 0,
					(sockaddr*)&clientAddr, addrLen);
			}
			else {
				processBinaryData(buffer, bytesReceived);
				const char* ack = "OK";
				sendto(serverSocket, ack, 2, 0, (sockaddr*)&clientAddr, addrLen);
			}
		}
	}
}

void TouchPadServer::stop() {
	running = false;
	queueCV.notify_all();
	if (serverSocket != INVALID_SOCKET) {
		closesocket(serverSocket);
		serverSocket = INVALID_SOCKET;
	}
}
