
#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <cstdint>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

const int PORT = 5007;
const int BUFFER_SIZE = 4096;

bool sendAll(int sock, const char* data, size_t size)
{
    size_t sent = 0;

    while (sent < size)
    {
        ssize_t n = send(sock, data + sent, size - sent, 0);

        if (n <= 0)
            return false;

        sent += n;
    }

    return true;
}

bool receiveAll(int sock, char* data, size_t size)
{
    size_t received = 0;

    while (received < size)
    {
        ssize_t n = recv(sock, data + received,
                         size - received, 0);

        if (n <= 0)
            return false;

        received += n;
    }

    return true;
}

uint64_t swap64(uint64_t value)
{
    return __builtin_bswap64(value);
}

// Receiver
void receiver()
{
    int serverSock = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSock < 0)
    {
        perror("Socket failed");
        return;
    }

    int opt = 1;
    setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = INADDR_ANY;

    if (::bind(serverSock, (sockaddr*)&address,
               sizeof(address)) < 0)
    {
        perror("Bind failed");
        close(serverSock);
        return;
    }

    listen(serverSock, 5);

    cout << "Media Receiver waiting for connection..."
         << endl;

    int clientSock = accept(serverSock, nullptr, nullptr);

    if (clientSock < 0)
    {
        perror("Accept failed");
        close(serverSock);
        return;
    }

    cout << "Sender connected!" << endl;

    while (true)
    {
        uint32_t nameLength;

        if (!receiveAll(clientSock, (char*)&nameLength,
                        sizeof(nameLength)))
            break;

        nameLength = ntohl(nameLength);

        if (nameLength == 0 || nameLength > 255)
        {
            cout << "Invalid filename length." << endl;
            break;
        }

        string filename(nameLength, '\0');

        if (!receiveAll(clientSock, &filename[0], nameLength))
            break;

        uint64_t fileSize;

        if (!receiveAll(clientSock, (char*)&fileSize,
                        sizeof(fileSize)))
            break;

        fileSize = swap64(fileSize);

        cout << "\nReceiving file: " << filename << endl;
        cout << "File size: " << fileSize << " bytes" << endl;

        ofstream output("received_" + filename, ios::binary);

        if (!output)
        {
            cout << "Cannot create output file." << endl;
            break;
        }

        uint64_t remaining = fileSize;
        char buffer[BUFFER_SIZE];

        while (remaining > 0)
        {
            size_t chunk = remaining < BUFFER_SIZE
                           ? remaining : BUFFER_SIZE;

            if (!receiveAll(clientSock, buffer, chunk))
            {
                cout << "Transfer interrupted." << endl;
                break;
            }

            output.write(buffer, chunk);
            remaining -= chunk;
        }

        output.close();

        if (remaining == 0)
            cout << "File received successfully!" << endl;
        else
            break;

        string ack = "OK";
        sendAll(clientSock, ack.c_str(), ack.size());
    }

    cout << "\nTransfer session ended." << endl;

    close(clientSock);
    close(serverSock);
}

// Sender
void sender()
{
    int sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("Socket failed");
        return;
    }

    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (sockaddr*)&address,
                sizeof(address)) < 0)
    {
        perror("Connection failed");
        close(sock);
        return;
    }

    cout << "Connected to Media Receiver!" << endl;

    int count;

    cout << "How many files do you want to transfer? ";
    cin >> count;

    if (count < 1 || count > 10)
    {
        cout << "Enter a number between 1 and 10." << endl;
        close(sock);
        return;
    }

    for (int i = 0; i < count; i++)
    {
        string filename;

        cout << "\nEnter audio/video filename: ";
        cin >> filename;

        ifstream input(filename, ios::binary | ios::ate);

        if (!input)
        {
            cout << "File not found: " << filename << endl;
            continue;
        }

        uint64_t fileSize = input.tellg();
        input.seekg(0, ios::beg);

        uint32_t nameLength = htonl(filename.size());

        if (!sendAll(sock, (char*)&nameLength, sizeof(nameLength)) ||
            !sendAll(sock, filename.c_str(), filename.size()))
        {
            cout << "Sending filename failed." << endl;
            input.close();
            break;
        }

        uint64_t networkSize = swap64(fileSize);

        if (!sendAll(sock, (char*)&networkSize, sizeof(networkSize)))
        {
            cout << "Sending file size failed." << endl;
            input.close();
            break;
        }

        char buffer[BUFFER_SIZE];

        while (input.read(buffer, sizeof(buffer)) ||
               input.gcount() > 0)
        {
            if (!sendAll(sock, buffer, input.gcount()))
            {
                cout << "File transfer failed." << endl;
                input.close();
                close(sock);
                return;
            }
        }

        input.close();

        char ack[2];

        if (!receiveAll(sock, ack, sizeof(ack)))
        {
            cout << "Receiver acknowledgement missing." << endl;
            break;
        }

        if (string(ack, 2) == "OK")
            cout << "File sent successfully!" << endl;
    }

    cout << "\nMedia transfer completed." << endl;

    close(sock);
}

int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        cout << "Usage:" << endl;
        cout << "./TCP_MediaTransfer recv" << endl;
        cout << "./TCP_MediaTransfer send" << endl;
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
