
#include <iostream>
#include <thread>
#include <vector>
#include <mutex>
#include <string>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

using namespace std;

vector<int> clients;
mutex mtx;

void broadcastMessage(string msg, int sender)
{
    lock_guard<mutex> lock(mtx);

    for (int client : clients)
    {
        if (client != sender)
        {
            send(client, msg.c_str(), msg.size(), 0);
        }
    }
}

void handleClient(int clientSocket)
{
    char buffer[1024];

    while (true)
    {
        int bytes = recv(clientSocket, buffer,
                         sizeof(buffer), 0);

        if (bytes <= 0)
            break;

        string message(buffer, bytes);

        cout << "Client: " << message << endl;
        broadcastMessage(message, clientSocket);
    }

    {
        lock_guard<mutex> lock(mtx);

        for (auto it = clients.begin(); it != clients.end(); ++it)
        {
            if (*it == clientSocket)
            {
                clients.erase(it);
                break;
            }
        }
    }

    close(clientSocket);
    cout << "Client disconnected." << endl;
}

int main()
{
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket < 0)
    {
        cerr << "Socket creation failed!" << endl;
        return 1;
    }

    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    sockaddr_in serverAddr{};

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

    if (listen(serverSocket, 5) < 0)
    {
        perror("Listen failed");
        close(serverSocket);
        return 1;
    }

    cout << "TCP Chat Server Started..." << endl;
    cout << "Listening on port 8080..." << endl;

    while (true)
    {
        int clientSocket = accept(serverSocket, nullptr, nullptr);

        if (clientSocket < 0)
            continue;

        {
            lock_guard<mutex> lock(mtx);
            clients.push_back(clientSocket);
        }

        cout << "New client connected!" << endl;

        thread(handleClient, clientSocket).detach();
    }

    close(serverSocket);
    return 0;
}
