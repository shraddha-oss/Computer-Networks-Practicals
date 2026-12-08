
#include <iostream>
#include <fstream>
#include <string>
#include <cstring>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

const int PORT = 5005;
const int BUFFER_SIZE = 1024;

// Send all bytes reliably
bool sendAll(int sock, const char* data, size_t length)
{
    size_t sent = 0;

    while (sent < length)
    {
        ssize_t n = send(sock, data + sent, length - sent, 0);

        if (n <= 0)
            return false;

        sent += n;
    }

    return true;
}

// Receive exact number of bytes
bool receiveAll(int sock, char* data, size_t length)
{
    size_t received = 0;

    while (received < length)
    {
        ssize_t n = recv(sock, data + received,
                         length - received, 0);

        if (n <= 0)
            return false;

        received += n;
    }

    return true;
}

// Receiver
void receiver()
{
    int serverSock = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSock < 0)
    {
        perror("Socket creation failed");
        return;
    }

    int opt = 1;
    setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    sockaddr_in serverAddress = {};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    if (::bind(serverSock, (sockaddr*)&serverAddress,
               sizeof(serverAddress)) < 0)
    {
        perror("Bind failed");
        close(serverSock);
        return;
    }

    if (listen(serverSock, 5) < 0)
    {
        perror("Listen failed");
        close(serverSock);
        return;
    }

    cout << "TCP Receiver waiting for connection..." << endl;

    sockaddr_in clientAddress = {};
    socklen_t clientLen = sizeof(clientAddress);

    int clientSock = accept(serverSock,
                            (sockaddr*)&clientAddress,
                            &clientLen);

    if (clientSock < 0)
    {
        perror("Accept failed");
        close(serverSock);
        return;
    }

    cout << "Client connected!" << endl;

    char buffer[BUFFER_SIZE];

    // Receive Hello message
    ssize_t n = recv(clientSock, buffer, sizeof(buffer), 0);

    if (n > 0)
    {
        cout << "Message received: "
             << string(buffer, n) << endl;
    }

    // Send response
    string reply = "Hello from Receiver!";
    sendAll(clientSock, reply.c_str(), reply.size());

    // Receive file name length
    uint32_t nameLength;

    if (!receiveAll(clientSock, (char*)&nameLength,
                     sizeof(nameLength)))
    {
        cout << "File name not received." << endl;
        close(clientSock);
        close(serverSock);
        return;
    }

    nameLength = ntohl(nameLength);

    if (nameLength == 0 || nameLength > 255)
    {
        cout << "Invalid file name length." << endl;
        close(clientSock);
        close(serverSock);
        return;
    }

    string filename(nameLength, '\0');

    if (!receiveAll(clientSock, &filename[0], nameLength))
    {
        cout << "File name incomplete." << endl;
        close(clientSock);
        close(serverSock);
        return;
    }

    // Receive file size
    uint64_t fileSize;

    if (!receiveAll(clientSock, (char*)&fileSize,
                    sizeof(fileSize)))
    {
        cout << "File size not received." << endl;
        close(clientSock);
        close(serverSock);
        return;
    }

    fileSize = __builtin_bswap64(fileSize);

    ofstream file("received_" + filename, ios::binary);

    if (!file)
    {
        cout << "Cannot create received file." << endl;
        close(clientSock);
        close(serverSock);
        return;
    }

    uint64_t remaining = fileSize;

    while (remaining > 0)
    {
        char data[BUFFER_SIZE];

        size_t chunk = remaining < BUFFER_SIZE
                       ? remaining : BUFFER_SIZE;

        if (!receiveAll(clientSock, data, chunk))
        {
            cout << "File transfer interrupted." << endl;
            break;
        }

        file.write(data, chunk);
        remaining -= chunk;
    }

    file.close();

    if (remaining == 0)
        cout << "File received successfully!" << endl;

    close(clientSock);
    close(serverSock);
}

// Sender
void sender()
{
    int sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        return;
    }

    sockaddr_in serverAddress = {};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (sockaddr*)&serverAddress,
                sizeof(serverAddress)) < 0)
    {
        perror("Connection failed");
        close(sock);
        return;
    }

    cout << "Connected to TCP Receiver!" << endl;

    // Send Hello message
    string message = "Hello from Sender!";

    sendAll(sock, message.c_str(), message.size());

    char reply[BUFFER_SIZE];

    ssize_t n = recv(sock, reply, sizeof(reply), 0);

    if (n > 0)
        cout << "Server reply: " << string(reply, n) << endl;

    // Ask for file
    string filename;

    cout << "Enter file name to transfer: ";
    cin >> filename;

    ifstream file(filename, ios::binary | ios::ate);

    if (!file)
    {
        cout << "File not found!" << endl;
        close(sock);
        return;
    }

    uint64_t fileSize = file.tellg();
    file.seekg(0, ios::beg);

    uint32_t nameLength = htonl(filename.size());

    sendAll(sock, (char*)&nameLength, sizeof(nameLength));
    sendAll(sock, filename.c_str(), filename.size());

    uint64_t networkSize = __builtin_bswap64(fileSize);

    sendAll(sock, (char*)&networkSize, sizeof(networkSize));

    char data[BUFFER_SIZE];

    while (file.read(data, sizeof(data)) || file.gcount() > 0)
    {
        if (!sendAll(sock, data, file.gcount()))
        {
            cout << "File transfer failed." << endl;
            file.close();
            close(sock);
            return;
        }
    }

    file.close();

    cout << "File sent successfully!" << endl;

    close(sock);
}

int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        cout << "Usage:" << endl;
        cout << "./TCPFileTransfer recv" << endl;
        cout << "./TCPFileTransfer send" << endl;
        return 1;
    }

    string mode = argv[1];

    if (mode == "recv")
        receiver();
    else if (mode == "send")
        sender();
    else
        cout << "Invalid mode!" << endl;

    return 0;
}
