
#include <iostream>
#include <string>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

int main()
{
    int sock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(9000);
    receiver.sin_addr.s_addr = inet_addr("127.0.0.1");

    char ch;

    cout << "Enter a character: ";
    cin >> ch;

    int h[14] = {0};

    // Positions of data bits
    int pos[] = {3, 5, 6, 7, 9, 10, 11, 12};

    // Convert ASCII into binary and place data bits
    int ascii = (unsigned char)ch;

    for (int i = 0; i < 8; i++)
    {
        h[pos[i]] = (ascii >> (7 - i)) & 1;
    }

    // Calculate parity bits
    int parity[] = {1, 2, 4, 8};

    for (int p : parity)
    {
        int x = 0;

        for (int i = 1; i <= 12; i++)
        {
            if (i & p)
                x ^= h[i];
        }

        h[p] = x;
    }

    // Overall parity bit
    for (int i = 1; i <= 12; i++)
        h[13] ^= h[i];

    cout << "\nASCII value: " << ascii;

    cout << "\nHamming code: ";

    for (int i = 1; i <= 13; i++)
        cout << h[i];

    // Introduce error
    int error;

    cout << "\nEnter error position (0 for no error): ";
    cin >> error;

    if (error >= 1 && error <= 13)
        h[error] ^= 1;

    else if (error != 0)
    {
        cout << "Invalid position!";
        close(sock);
        return 1;
    }

    // Prepare packet
    char packet[13];

    for (int i = 1; i <= 13; i++)
        packet[i - 1] = h[i] + '0';

    sendto(sock, packet, sizeof(packet), 0,
           (sockaddr*)&receiver, sizeof(receiver));

    cout << "\n\nPacket sent successfully!\n";

    close(sock);

    return 0;
}
