
#include <iostream>
#include <thread>
#include <atomic>
#include <string>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>

using namespace std;

int main()
{
    int clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (clientSocket < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    // Prevent receiver thread from blocking forever
    timeval timeout{};
    timeout.tv_sec = 1;
    timeout.tv_usec = 0;

    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO,
               &timeout, sizeof(timeout));

    sockaddr_in serverAddr{};

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);

    if (inet_pton(AF_INET, "127.0.0.1",
                  &serverAddr.sin_addr) <= 0)
    {
        cout << "Invalid server address" << endl;
        close(clientSocket);
        return 1;
    }

    string join = "JOIN";

    if (sendto(clientSocket, join.c_str(), join.size(), 0,
               (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0)
    {
        perror("JOIN send failed");
        close(clientSocket);
        return 1;
    }

    cout << "JOIN request sent to UDP server!" << endl;

    atomic<bool> running(true);

    thread receiver([&]()
    {
        char buffer[1024];

        while (running)
        {
            memset(buffer, 0, sizeof(buffer));

            int bytes = recvfrom(clientSocket, buffer,
                                 sizeof(buffer), 0,
                                 nullptr, nullptr);

            if (bytes > 0)
            {
                cout << "\nReceived: "
                     << string(buffer, bytes) << endl;
                cout << "Enter message: ";
                cout.flush();
            }
        }
    });

    string message;

    while (true)
    {
        cout << "Enter message: ";
        if (!getline(cin, message))
            break;

        if (message == "exit")
            break;

        if (sendto(clientSocket, message.c_str(),
                   message.size(), 0,
                   (sockaddr*)&serverAddr,
                   sizeof(serverAddr)) < 0)
        {
            perror("Message send failed");
        }
    }

    running = false;
    receiver.join();

    close(clientSocket);

    return 0;
}
