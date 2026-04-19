#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <chrono>
#include "Protocol.h"

#pragma comment(lib, "ws2_32.lib")

using namespace std;

bool recvAll(SOCKET socket, char* buffer, size_t length) {
    size_t totalRecv = 0;
    while (totalRecv < length) {
        int bytes = recv(socket, buffer + totalRecv, length - totalRecv, 0);
        if (bytes <= 0) return false;
        totalRecv += bytes;
    }
    return true;
}

bool sendAll(SOCKET socket, const char* buffer, size_t length) {
    size_t totalSent = 0;
    while (totalSent < length) {
        int bytes = send(socket, buffer + totalSent, length - totalSent, 0);
        if (bytes <= 0) return false;
        totalSent += bytes;
    }
    return true;
}

int main() {
    const int N = 1000;
    const int numThreads = 4;


    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "Error initialization Winsock" << endl;
        return -1;
    }

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    if (connect(clientSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cerr << "Error connection to server" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return -1;
    }
    cout << "Connected to server!" << endl;


    MessageHeader configHeader = {CMD_CONFIG, STATUS_OK, 0, htonl(8)};
    uint32_t configData[2] = { htonl(N), htonl(numThreads) };
    sendAll(clientSocket, (char*)&configHeader, sizeof(configHeader));
    sendAll(clientSocket, (char*)configData, sizeof(configData));

    MessageHeader ack;
    recvAll(clientSocket, (char*)&ack, sizeof(ack));
    if (ack.commandId == ACK_CONFIG) cout << "[OK] Server gets config." << endl;

    int** matrix = new int*[N];
    for (int i = 0; i < N; i++) matrix[i] = new int[N];
    srand(time(NULL));
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            matrix[i][j] = rand() % 100;


    cout << "Sending matrix to server..." << endl;
    MessageHeader dataHeader = {CMD_DATA_SEND, STATUS_OK, 0, htonl(N * N * sizeof(int32_t))};
    sendAll(clientSocket, (char*)&dataHeader, sizeof(dataHeader));

    for (int i = 0; i < N; i++) {
        int32_t* rowBuffer = new int32_t[N];
        for (int j = 0; j < N; j++) rowBuffer[j] = htonl(matrix[i][j]);
        sendAll(clientSocket, (char*)rowBuffer, N * sizeof(int32_t));
        delete[] rowBuffer;
    }
    recvAll(clientSocket, (char*)&ack, sizeof(ack));
    if (ack.commandId == ACK_DATA) cout << "[OK] Data loaded." << endl;


    auto start_time = chrono::high_resolution_clock::now();
    MessageHeader startHeader = {CMD_START_CALC, STATUS_OK, 0, htonl(0)};
    sendAll(clientSocket, (char*)&startHeader, sizeof(startHeader));
    recvAll(clientSocket, (char*)&ack, sizeof(ack));
    cout << "[OK] Comand to calculation upload." << endl;


    while (true) {
        MessageHeader statHeader = {CMD_CHECK_STAT, STATUS_OK, 0, htonl(0)};
        sendAll(clientSocket, (char*)&statHeader, sizeof(statHeader));

        recvAll(clientSocket, (char*)&ack, sizeof(ack));
        uint8_t statusRes;
        recvAll(clientSocket, (char*)&statusRes, sizeof(statusRes));

        if (statusRes == CALC_DONE) {
            cout << "Server done calculating." << endl;
            break;
        }
        Sleep(100);
    }


    MessageHeader getHeader = {CMD_GET_RESULT, STATUS_OK, 0, htonl(0)};
    sendAll(clientSocket, (char*)&getHeader, sizeof(getHeader));

    recvAll(clientSocket, (char*)&ack, sizeof(ack));
    for (int i = 0; i < N; i++) {
        recvAll(clientSocket, (char*)matrix[i], N * sizeof(int32_t));
        for (int j = 0; j < N; j++) {
            matrix[i][j] = ntohl(matrix[i][j]);
        }
    }

    auto end_time = chrono::high_resolution_clock::now();
    chrono::duration<double> duration_sec = end_time - start_time;
    cout << "[OK] Result getting! Total time: " << duration_sec.count() << " seconds" << endl;

    for (int i = 0; i < N; i++) delete[] matrix[i];
    delete[] matrix;

    closesocket(clientSocket);
    WSACleanup();
    return 0;
}