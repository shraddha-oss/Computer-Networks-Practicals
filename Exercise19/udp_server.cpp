
#include <iostream>
#include <vector>
#include <mutex>
#include <string>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

using namespace std;

vector<sockaddr_in> clients;
mutex mtx;

bool sameClient(const sockaddr_in& a, const sockaddr_in& b)
{
    return a.sin_port == b.sin_port &&
           a.sin_addr.s_addr == b.sin_addr.s_addr;
}

int main()
{
    int serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (serverSocket < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    sockaddr_in serverAddr{}, clientAddr{};

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (::bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) < 0)
    {
        perror("Bind failed");
        close(serverSocket);
        return 1;
    }

    cout << "UDP Chat Server Started..." << endl;
    cout << "Listening on port 8080..." << endl;

    char buffer[1024];

    while (true)
    {
        socklen_t len = sizeof(clientAddr);

        int bytes = recvfrom(serverSocket, buffer,
                             sizeof(buffer), 0,
                             (sockaddr*)&clientAddr, &len);

        if (bytes < 0)
        {
            perror("recvfrom failed");
            continue;
        }

        string message(buffer, bytes);

        if (message == "JOIN")
        {
            lock_guard<mutex> lock(mtx);

            bool found = false;

            for (auto c : clients)
            {
                if (sameClient(c, clientAddr))
                    found = true;
            }

            if (!found)
            {
                clients.push_back(clientAddr);
                cout << "New client joined!" << endl;
            }

            continue;
        }

        cout << "Client: " << message << endl;

        lock_guard<mutex> lock(mtx);

        for (auto c : clients)
        {
            if (!sameClient(c, clientAddr))
            {
                int sent = sendto(serverSocket, message.c_str(),
                                  message.size(), 0,
                                  (sockaddr*)&c, sizeof(c));

                if (sent < 0)
                    perror("sendto failed");
            }
        }
    }

    close(serverSocket);
    return 0;
}
