#include <iostream>
#include <thread>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>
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

void sendAck(SOCKET clientSocket, uint8_t ackCommand, uint8_t status = STATUS_OK) {
    MessageHeader ack;
    ack.commandId = ackCommand;
    ack.status = status;
    ack.reserved = 0;
    ack.payloadSize = htonl(0);
    sendAll(clientSocket, (const char*)&ack, sizeof(ack));
}

void handleClient(SOCKET clientSocket) {
    cout << "[Client connected] Thread: " << this_thread::get_id() << endl;

    int N = 0;
    int numThreads = 1;
    int** matrix = nullptr;
    bool isCalcDone = false;

    while (true) {
        MessageHeader header;
        if (!recvAll(clientSocket, (char*)&header, sizeof(header))) {
            cout << "[Client disconnected]" << endl;
            break;
        }

        uint32_t payloadSize = ntohl(header.payloadSize);

        if (header.commandId == CMD_CONFIG) {
            uint32_t configData[2];
            if (recvAll(clientSocket, (char*)configData, sizeof(configData))) {
                N = ntohl(configData[0]);
                numThreads = ntohl(configData[1]);

                matrix = new int*[N];
                for (int i = 0; i < N; i++) {
                    matrix[i] = new int[N];
                }
                cout << "Getting config: N=" << N << ", threads=" << numThreads << endl;
                sendAck(clientSocket, ACK_CONFIG);
            }
        }
        else if (header.commandId == CMD_DATA_SEND) {
            cout << "Getting matrix data..." << endl;
            for (int i = 0; i < N; i++) {
                recvAll(clientSocket, (char*)matrix[i], N * sizeof(int32_t));
                for (int j = 0; j < N; j++) {
                    matrix[i][j] = ntohl(matrix[i][j]);
                }
            }
            sendAck(clientSocket, ACK_DATA);
        }
        else if (header.commandId == CMD_START_CALC) {
            cout << "Calculating..." << endl;
            isCalcDone = false;
            sendAck(clientSocket, ACK_START);

            thread* threads = new thread[numThreads];
            int chunkSize = N / numThreads;

            for (int t = 0; t < numThreads; ++t) {
                int start_row = t * chunkSize;
                int end_row = (t == numThreads - 1) ? N : (t + 1) * chunkSize;

                threads[t] = thread([matrix, N, start_row, end_row]() {
                    for (int i = start_row; i < end_row; ++i) {
                        int limit = N - 1 - i;
                        for (int j = 0; j < limit; ++j) {
                            swap(matrix[i][j], matrix[N - 1 - j][N - 1 - i]);
                        }
                    }
                });
            }

            for (int i = 0; i < numThreads; ++i) {
                threads[i].join();
            }
            delete[] threads;

            isCalcDone = true;
            cout << "Calculating done." << endl;
        }
        else if (header.commandId == CMD_CHECK_STAT) {
            MessageHeader res;
            res.commandId = STATUS_RES;
            res.status = STATUS_OK;
            res.payloadSize = htonl(1);
            sendAll(clientSocket, (const char*)&res, sizeof(res));

            uint8_t stat = isCalcDone ? CALC_DONE : CALC_IN_PROGRESS;
            sendAll(clientSocket, (const char*)&stat, sizeof(stat));
        }
        else if (header.commandId == CMD_GET_RESULT) {
            cout << "Sending result..." << endl;
            MessageHeader res;
            res.commandId = RESULT_DATA;
            res.status = STATUS_OK;
            res.payloadSize = htonl(N * N * sizeof(int32_t));
            sendAll(clientSocket, (const char*)&res, sizeof(res));

            for (int i = 0; i < N; i++) {
                int32_t* rowBuffer = new int32_t[N];
                for (int j = 0; j < N; j++) {
                    rowBuffer[j] = htonl(matrix[i][j]);
                }
                sendAll(clientSocket, (const char*)rowBuffer, N * sizeof(int32_t));
                delete[] rowBuffer;
            }
        }
    }

    if (matrix != nullptr) {
        for (int i = 0; i < N; i++) delete[] matrix[i];
        delete[] matrix;
    }
    closesocket(clientSocket);
}

int main() {

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "Error initialization Winsock" << endl;
        return -1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == INVALID_SOCKET) {
        cerr << "Error making socket" << endl;
        WSACleanup();
        return -1;
    }


    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cerr << "Error Bind" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return -1;
    }

    listen(serverSocket, 5);
    cout << "Windows-server is working on port 8080..." << endl;

    while (true) {
        sockaddr_in clientAddr{};
        int clientSize = sizeof(clientAddr);
        SOCKET clientSocket = accept(serverSocket, (struct sockaddr*)&clientAddr, &clientSize);

        if (clientSocket != INVALID_SOCKET) {
            thread(handleClient, clientSocket).detach();
        }
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}