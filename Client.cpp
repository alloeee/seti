#include <winsock2.h>
#include <iostream>
#include <WS2tcpip.h>
#include <string>
#include <windows.h>
#include <thread>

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

void ReceiveMessages(SOCKET sock) {
    MyPackage pack;
    while (true) {
        int bytes = recv(sock, (char*)&pack, sizeof(MyPackage), 0);
        if (bytes <= 0) {
            cout << "\n[СИСТЕМА]: Соединение с сервером потеряно." << endl;
            break;
        }

        if (pack.type == CONNECT) {
            cout << "\n[ЧАТ]: Участник " << pack.name << " вошел в чат!" << endl;
        }
        else if (pack.type == DISCONNECT) {
            cout << "\n[ЧАТ]: Участник " << pack.name << " покинул чат." << endl;
        }
        else if (pack.type == MESSAGE) {
            cout << "\n[" << pack.name << "]: " << pack.text << endl;
        }
        else if (pack.type == PRIVATE) {
            cout << "\n[ЛИЧНОЕ от " << pack.name << "]: " << pack.text << endl;
        }
    }
}

int main() {
    setlocale(LC_ALL, "ru");
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);

    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET connectSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(5555);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr); 

    if (connect(connectSocket, (SOCKADDR*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Ошибка подключения к серверу!" << endl;
        WSACleanup();
        return 1;
    }

    MyPackage pack;

    cout << "Введите ваш ник для чата: ";
    string nickname;
    getline(cin, nickname);
    strcpy_s(pack.name, nickname.c_str());


    pack.type = CONNECT;
    send(connectSocket, (char*)&pack, sizeof(MyPackage), 0);

    cout << "\nВы успешно вошли в чат под ником: " << pack.name << endl;
    cout << "Чтобы отправить личное сообщение, используйте формат: /w Ник Текст" << endl;
    cout << "Для обычного сообщения просто пишите текст.\n" << endl;


    thread(ReceiveMessages, connectSocket).detach();


    while (true) {
        string input;
        getline(cin, input);

        if (input.empty()) continue;


        if (input.rfind("/w ", 0) == 0) {
            pack.type = PRIVATE;


            string rest = input.substr(3);
            size_t spacePos = rest.find(' ');

            if (spacePos != string::npos) {
                string targetName = rest.substr(0, spacePos);
                string messageText = rest.substr(spacePos + 1);

                strcpy_s(pack.target, targetName.c_str());
                strcpy_s(pack.text, messageText.c_str());
            }
            else {
                cout << "[СИСТЕМА]: Неверный формат привата. Надо: /w Ник Текст" << endl;
                continue;
            }
        }

        else {
            pack.type = MESSAGE;
            strcpy_s(pack.text, input.c_str());
        }


        send(connectSocket, (char*)&pack, sizeof(MyPackage), 0);
    }

    closesocket(connectSocket);
    WSACleanup();
    return 0;
}