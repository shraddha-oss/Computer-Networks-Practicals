
#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <cstdint>
#include <cstdlib>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/time.h>

using namespace std;

const int PORT = 5008;
const int BUFFER_SIZE = 4096;

// Send a UDP packet
bool sendPacket(int sock, sockaddr_in address,
                const string& message)
{
    ssize_t n = sendto(sock, message.data(), message.size(), 0,
                       (sockaddr*)&address, sizeof(address));

    return n == (ssize_t)message.size();
}

// Receive a UDP packet
string receivePacket(int sock, sockaddr_in& address)
{
    char buffer[BUFFER_SIZE + 512];

    socklen_t len = sizeof(address);

    ssize_t n = recvfrom(sock, buffer, sizeof(buffer) - 1, 0,
                         (sockaddr*)&address, &len);

    if (n < 0)
        return "";

    return string(buffer, n);
}

// Receiver
void receiver(int sock, sockaddr_in address)
{
    if (::bind(sock, (sockaddr*)&address,
               sizeof(address)) < 0)
    {
        perror("Bind failed");
        return;
    }

    timeval timeout = {5, 0};

    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               &timeout, sizeof(timeout));

    cout << "UDP File Receiver waiting..." << endl;

    while (true)
    {
        sockaddr_in senderAddress = {};

        string packet = receivePacket(sock, senderAddress);

        if (packet.empty())
        {
            cout << "Waiting for sender..." << endl;
            continue;
        }

        if (packet.find("START|") == 0)
        {
            size_t pos = packet.find('|', 6);

            if (pos == string::npos)
                continue;

            string filename = packet.substr(6, pos - 6);
            uint64_t fileSize = stoull(packet.substr(pos + 1));

            ofstream output("received_" + filename, ios::binary);

            if (!output)
            {
                cout << "Cannot create output file." << endl;
                continue;
            }

            cout << "\nReceiving file: " << filename << endl;
            cout << "File size: " << fileSize << " bytes" << endl;

            sendPacket(sock, senderAddress, "READY");

            uint64_t received = 0;
            uint32_t expectedSeq = 0;

            while (received < fileSize)
            {
                sockaddr_in currentSender = {};

                string data = receivePacket(sock, currentSender);

                if (data.empty())
                    continue;

                if (data.find("DATA|") != 0)
                    continue;

                size_t separator = data.find('|', 5);

                if (separator == string::npos)
                    continue;

                uint32_t seq = stoul(data.substr(5, separator - 5));
                string content = data.substr(separator + 1);

                if (seq == expectedSeq)
                {
                    output.write(content.data(), content.size());
                    received += content.size();
                    expectedSeq++;

                    cout << "Received packet: " << seq << endl;
                }
                else if (seq >= expectedSeq)
                {
                    cout << "Out-of-order packet: " << seq << endl;
                }

                // Acknowledge last correctly received packet
                string ack = "ACK|" + to_string(expectedSeq - 1);

                sendPacket(sock, currentSender, ack);
            }

            output.close();

            cout << "File received successfully!" << endl;

            sendPacket(sock, senderAddress, "DONE");
        }
    }
}

// Sender
void sender(int sock, sockaddr_in address)
{
    string filename;

    cout << "Enter file name: ";
    cin >> filename;

    ifstream input(filename, ios::binary | ios::ate);

    if (!input)
    {
        cout << "File not found!" << endl;
        return;
    }

    uint64_t fileSize = input.tellg();
    input.seekg(0, ios::beg);

    // Send START information
    string start = "START|" + filename + "|" +
                   to_string(fileSize);

    sendPacket(sock, address, start);

    timeval timeout = {2, 0};

    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               &timeout, sizeof(timeout));

    char buffer[BUFFER_SIZE + 512];

    bool ready = false;

    while (!ready)
    {
        sockaddr_in receiverAddress = {};

        string response = receivePacket(sock, receiverAddress);

        if (response == "READY")
            ready = true;
        else
            sendPacket(sock, address, start);
    }

    cout << "Receiver ready. Starting transfer..." << endl;

    uint32_t seq = 0;

    while (true)
    {
        char data[BUFFER_SIZE];

        input.read(data, BUFFER_SIZE);
        streamsize bytesRead = input.gcount();

        if (bytesRead <= 0)
            break;

        string content(data, bytesRead);

        string packet = "DATA|" + to_string(seq) + "|" + content;

        bool acknowledged = false;
        int retries = 0;

        while (!acknowledged)
        {
            sendPacket(sock, address, packet);

            sockaddr_in receiverAddress = {};

            string response = receivePacket(sock, receiverAddress);

            if (response == "ACK|" + to_string(seq))
            {
                cout << "Packet " << seq << " acknowledged."
                     << endl;

                acknowledged = true;
            }
            else
            {
                retries++;

                cout << "ACK not received. Retrying packet "
                     << seq << endl;

                if (retries >= 10)
                {
                    cout << "Maximum retries reached." << endl;
                    input.close();
                    return;
                }
            }
        }

        seq++;
    }

    input.close();

    cout << "Waiting for receiver confirmation..." << endl;

    while (true)
    {
        sockaddr_in receiverAddress = {};

        string response = receivePacket(sock, receiverAddress);

        if (response == "DONE")
            break;
    }

    cout << "\nFile transferred successfully!" << endl;
}

// Main
int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        cout << "Usage:" << endl;
        cout << "./UDP_FileTransfer recv" << endl;
        cout << "./UDP_FileTransfer send" << endl;
        return 1;
    }

    int sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    sockaddr_in address = {};

    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");

    string mode = argv[1];

    if (mode == "recv")
        receiver(sock, address);
    else if (mode == "send")
        sender(sock, address);
    else
        cout << "Invalid mode!" << endl;

    close(sock);

    return 0;
}
