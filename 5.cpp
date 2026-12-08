
#include <iostream>
#include <string>
#include <cstring>
#include <cstdio>
#include <cstdlib>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/time.h>

using namespace std;

const int PORT = 5002;

// Receiver
void receiver(int sock, sockaddr_in address)
{
    if (::bind(sock, (struct sockaddr*)&address,
               sizeof(address)) < 0)
    {
        perror("Bind failed");
        return;
    }

    cout << "One-Bit ARQ Receiver waiting..." << endl;

    int expectedSeq = 0;

    while (true)
    {
        char buffer[1024];

        sockaddr_in senderAddress = {};
        socklen_t senderLen = sizeof(senderAddress);

        ssize_t n = recvfrom(sock, buffer, sizeof(buffer) - 1,
                             0, (struct sockaddr*)&senderAddress,
                             &senderLen);

        if (n < 0)
        {
            perror("Receive failed");
            break;
        }

        buffer[n] = '\0';

        string frame(buffer);

        size_t pos = frame.find('|');

        if (pos == string::npos)
            continue;

        int seq = atoi(frame.substr(0, pos).c_str());
        string data = frame.substr(pos + 1);

        cout << "\nFrame received: " << frame << endl;

        if (seq == expectedSeq)
        {
            cout << "New frame accepted: " << data << endl;

            expectedSeq = 1 - expectedSeq;
        }
        else
        {
            cout << "Duplicate frame received. Discarding data."
                 << endl;
        }

        // Send acknowledgement
        string ack = "ACK|" + to_string(seq);

        sendto(sock, ack.c_str(), ack.size(), 0,
               (struct sockaddr*)&senderAddress,
               senderLen);

        cout << "Acknowledgement sent: " << ack << endl;
    }
}

// Sender
void sender(int sock, sockaddr_in address)
{
    string message;

    cout << "Enter message to send: ";
    getline(cin >> ws, message);

    int seq = 0;

    // Set acknowledgement timeout
    timeval timeout;
    timeout.tv_sec = 2;
    timeout.tv_usec = 0;

    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               &timeout, sizeof(timeout));

    for (char ch : message)
    {
        string frame = to_string(seq) + "|" + ch;

        bool acknowledged = false;

        while (!acknowledged)
        {
            cout << "\nSending frame: " << frame << endl;

            sendto(sock, frame.c_str(), frame.size(), 0,
                   (struct sockaddr*)&address,
                   sizeof(address));

            char buffer[100];

            ssize_t n = recvfrom(sock, buffer, sizeof(buffer) - 1,
                                 0, NULL, NULL);

            if (n < 0)
            {
                cout << "ACK not received. Retransmitting frame..."
                     << endl;
                continue;
            }

            buffer[n] = '\0';

            string ack(buffer);

            cout << "Received: " << ack << endl;

            if (ack == "ACK|" + to_string(seq))
            {
                cout << "Frame " << seq << " acknowledged!"
                     << endl;

                acknowledged = true;
            }
        }

        // Alternate sequence number: 0 -> 1 -> 0
        seq = 1 - seq;
    }

    cout << "\nAll frames transmitted successfully!" << endl;
}

// Main
int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        cout << "Usage:\n";
        cout << "./arq recv\n";
        cout << "./arq send\n";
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
        cout << "Invalid mode! Use send or recv.\n";

    close(sock);

    return 0;
}
