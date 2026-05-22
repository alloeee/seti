#include <winsock2.h>
#include <iostream>
#include <WS2tcpip.h>
#include <string>
#include <windows.h>
#include <thread> 
#include <map>
#include <mutex>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

enum PacketType {
    CONNECT,
    DISCONNECT,
    MESSAGE,
    PRIVATE
};


struct MyPackage {
    int type;          
    char name[32];    
    char target[32];   
    char text[256];    
};


map<SOCKET, string> clients;
mutex clientsMutex; 

//Функция рассылки сообщения всем, кроме отправителя 
void BroadcastMessage(MyPackage pack, SOCKET senderSocket) {
    lock_guard<mutex> lock(clientsMutex);
    for (auto const& [clientSocket, name] : clients) {
        if (clientSocket != senderSocket) {
            send(clientSocket, (char*)&pack, sizeof(MyPackage), 0);
        }
    }
}

//Поток для работы с каждым конкретным клиентом
void HandleClient(SOCKET clientSocket) {
    MyPackage pack;
    string myName = "";

    while (true) {
        int bytesReceived = recv(clientSocket, (char*)&pack, sizeof(MyPackage), 0);

        if (bytesReceived <= 0) {
            break;
        }

        if (pack.type == CONNECT) {
            myName = pack.name;

            {
                lock_guard<mutex> lock(clientsMutex);
                clients[clientSocket] = myName;
            }

            cout << "[СЕРВЕР]: Подключился участник " << myName << endl;

            BroadcastMessage(pack, clientSocket);
        }
        else if (pack.type == MESSAGE) {
            cout << "[ОБЩИЙ ЧАТ] " << pack.name << ": " << pack.text << endl;
            BroadcastMessage(pack, clientSocket);
        }
        else if (pack.type == PRIVATE) {
            cout << "[ПРИВАТ] Из " << pack.name << " для " << pack.target << ": " << pack.text << endl;

            lock_guard<mutex> lock(clientsMutex);
            bool found = false;
            for (auto const& [sock, name] : clients) {
                if (name == pack.target) {
                    send(sock, (char*)&pack, sizeof(MyPackage), 0);
                    found = true;
                    break;
                }
            }
        }
    }

    if (!myName.empty()) {
        MyPackage leavePack;
        leavePack.type = DISCONNECT;
        strcpy_s(leavePack.name, myName.c_str());

        cout << "[СЕРВЕР]: Участник " << myName << " покинул чат" << endl;
        BroadcastMessage(leavePack, clientSocket);

        lock_guard<mutex> lock(clientsMutex);
        clients.erase(clientSocket);
    }

    closesocket(clientSocket);
}

int main() {
    setlocale(LC_ALL, "ru");
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);

    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    sockaddr_in service;
    service.sin_family = AF_INET;
    service.sin_addr.s_addr = INADDR_ANY; //Слушаем на всех интерфейсах
    service.sin_port = htons(5555);

    bind(listenSocket, (SOCKADDR*)&service, sizeof(service));
    listen(listenSocket, SOMAXCONN);

    cout << "=== СЕРВЕР ПУБЛИЧНОГО И ПРИВАТНОГО ЧАТА ЗАПУЩЕН ===" << endl;
    cout << "Ожидание участников..." << endl << endl;

    while (true) {
        SOCKET newClient = accept(listenSocket, NULL, NULL);
        if (newClient != INVALID_SOCKET) {
            //Отдаем клиента в отдельный поток
            thread(HandleClient, newClient).detach();
        }
    }

    closesocket(listenSocket);
    WSACleanup();
    return 0;
}