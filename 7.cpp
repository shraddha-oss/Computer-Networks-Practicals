
#include <iostream>
#include <string>
#include <cstring>
#include <cstdlib>
#include <vector>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/time.h>

using namespace std;

const int PORT = 5004;
const int WINDOW_SIZE = 4;
const int MAX_FRAMES = 1000;

// Receiver
void receiver(int sock, sockaddr_in address)
{
    if (::bind(sock, (struct sockaddr*)&address,
               sizeof(address)) < 0)
    {
        perror("Bind failed");
        return;
    }

    vector<bool> received(MAX_FRAMES, false);

    cout << "Selective Repeat Receiver waiting..." << endl;

    while (true)
    {
        char buffer[100];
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
        {
            cout << "Transmission completed." << endl;
            break;
        }

        int seq = atoi(frame.c_str());

        if (seq < 0 || seq >= MAX_FRAMES)
            continue;

        cout << "\nReceived frame: " << seq << endl;

        if (!received[seq])
        {
            received[seq] = true;
            cout << "Frame accepted and buffered." << endl;
        }
        else
        {
            cout << "Duplicate frame received." << endl;
        }

        // Send individual acknowledgement
        string ack = "ACK|" + to_string(seq);

        sendto(sock, ack.c_str(), ack.size(), 0,
               (struct sockaddr*)&senderAddress, len);

        cout << "Sending " << ack << endl;
    }
}

// Sender
void sender(int sock, sockaddr_in address)
{
    int total;

    cout << "Enter number of frames (1-1000): ";
    cin >> total;

    if (total < 1 || total > MAX_FRAMES)
    {
        cout << "Invalid number of frames!" << endl;
        return;
    }

    vector<bool> acknowledged(total, false);

    timeval timeout;
    timeout.tv_sec = 2;
    timeout.tv_usec = 0;

    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               &timeout, sizeof(timeout));

    int base = 0;

    while (base < total)
    {
        int end = min(base + WINDOW_SIZE, total);

        cout << "\nSending window: " << base
             << " to " << end - 1 << endl;

        // Initially send every frame in the window
        for (int i = base; i < end; i++)
        {
            string frame = to_string(i);

            cout << "Sending frame: " << i << endl;

            sendto(sock, frame.c_str(), frame.size(), 0,
                   (struct sockaddr*)&address, sizeof(address));
        }

        int retries = 0;

        // Wait for individual ACKs
        while (true)
        {
            bool allAcked = true;

            for (int i = base; i < end; i++)
            {
                if (!acknowledged[i])
                    allAcked = false;
            }

            if (allAcked)
                break;

            char buffer[100];

            ssize_t n = recvfrom(sock, buffer, sizeof(buffer) - 1,
                                 0, NULL, NULL);

            if (n < 0)
            {
                retries++;

                if (retries > 5)
                {
                    cout << "Maximum retries reached. "
                         << "Stopping transmission." << endl;
                    return;
                }

                cout << "\nTimeout! Retransmitting only "
                     << "unacknowledged frames." << endl;

                for (int i = base; i < end; i++)
                {
                    if (!acknowledged[i])
                    {
                        string frame = to_string(i);

                        cout << "Retransmitting frame: "
                             << i << endl;

                        sendto(sock, frame.c_str(), frame.size(), 0,
                               (struct sockaddr*)&address,
                               sizeof(address));
                    }
                }

                continue;
            }

            buffer[n] = '\0';
            string ack(buffer);

            if (ack.find("ACK|") == 0)
            {
                int seq = atoi(ack.substr(4).c_str());

                if (seq >= base && seq < end &&
                    !acknowledged[seq])
                {
                    acknowledged[seq] = true;

                    cout << "Received ACK for frame: "
                         << seq << endl;
                }
            }
        }

        cout << "All frames in this window acknowledged!"
             << endl;

        base = end;
    }

    string endMessage = "END";

    sendto(sock, endMessage.c_str(), endMessage.size(), 0,
           (struct sockaddr*)&address, sizeof(address));

    cout << "\nAll frames transmitted successfully!" << endl;
}

// Main
int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        cout << "Usage: ./7 recv OR ./7 send" << endl;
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
