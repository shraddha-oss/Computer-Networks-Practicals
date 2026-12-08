
#include <iostream>
#include <thread>
#include <string>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

using namespace std;

int main()
{
    int clientSocket;
    sockaddr_in serverAddr{};

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) < 0)
    {
        cout << "Connection failed!" << endl;
        return 1;
    }

    cout << "Connected to TCP Chat Server!" << endl;

    thread receiver([&]()
    {
        char buffer[1024];

        while (true)
        {
            memset(buffer, 0, sizeof(buffer));

            int bytes = recv(clientSocket, buffer,
                             sizeof(buffer), 0);

            if (bytes <= 0)
                break;

            cout << "\nReceived: "
                 << string(buffer, bytes) << endl;
            cout << "Enter message: ";
            cout.flush();
        }
    });

    string message;

    while (true)
    {
        cout << "Enter message: ";
        getline(cin, message);

        if (message == "exit")
            break;

        send(clientSocket, message.c_str(), message.size(), 0);
    }

    shutdown(clientSocket, SHUT_RDWR);
    close(clientSocket);

    receiver.join();

    return 0;
}
