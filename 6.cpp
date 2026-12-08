
#include <iostream>
#include <string>
#include <cstring>
#include <cstdlib>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

const int PORT = 5003;
const int WINDOW_SIZE = 4;

// Receiver
void receiver(int sock, sockaddr_in address)
{
    if (::bind(sock, (struct sockaddr*)&address,
               sizeof(address)) < 0)
    {
        perror("Bind failed");
        return;
    }

    cout << "Go-Back-N Receiver waiting..." << endl;

    int expected = 0;

    while (true)
    {
        char buffer[1024];
        sockaddr_in senderAddress = {};
        socklen_t len = sizeof(senderAddress);

        ssize_t n = recvfrom(sock, buffer, sizeof(buffer) - 1,
                             0, (struct sockaddr*)&senderAddress, &len);

        if (n < 0)
        {
            perror("Receive failed");
            break;
        }

        buffer[n] = '\0';
        string frame(buffer);

        if (frame == "END")
            break;

        int seq = atoi(frame.c_str());

        cout << "\nReceived frame: " << seq << endl;

        if (seq == expected)
        {
            cout << "Frame accepted." << endl;
            expected++;
        }
        else
        {
            cout << "Out of order frame discarded." << endl;
        }

        string ack = "ACK|" + to_string(expected - 1);

        sendto(sock, ack.c_str(), ack.size(), 0,
               (struct sockaddr*)&senderAddress, len);

        cout << "Sending " << ack << endl;
    }
}

// Sender
void sender(int sock, sockaddr_in address)
{
    int total;

    cout << "Enter number of frames: ";
    cin >> total;

    int base = 0;
    int nextSeq = 0;

    while (base < total)
    {
        // Send frames within the window
        while (nextSeq < base + WINDOW_SIZE && nextSeq < total)
        {
            string frame = to_string(nextSeq);

            cout << "Sending frame: " << nextSeq << endl;

            sendto(sock, frame.c_str(), frame.size(), 0,
                   (struct sockaddr*)&address, sizeof(address));

            nextSeq++;
        }

        // Wait for cumulative ACK
        char buffer[100];

        timeval timeout;
        timeout.tv_sec = 3;
        timeout.tv_usec = 0;

        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
                   &timeout, sizeof(timeout));

        ssize_t n = recvfrom(sock, buffer, sizeof(buffer) - 1,
                             0, NULL, NULL);

        if (n < 0)
        {
            cout << "\nTimeout! Go back and retransmit from frame "
                 << base << endl;

            nextSeq = base;
            continue;
        }

        buffer[n] = '\0';
        string ack(buffer);

        cout << "Received: " << ack << endl;

        if (ack.find("ACK|") == 0)
        {
            int ackNo = atoi(ack.substr(4).c_str());

            if (ackNo >= base)
                base = ackNo + 1;
        }
    }

    cout << "\nAll frames sent successfully!" << endl;

    string end = "END";
    sendto(sock, end.c_str(), end.size(), 0,
           (struct sockaddr*)&address, sizeof(address));
}

// Main
int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        cout << "Usage: ./6 recv OR ./6 send" << endl;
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
