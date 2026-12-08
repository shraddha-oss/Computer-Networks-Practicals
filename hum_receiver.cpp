
#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

using namespace std;

int main()
{
    int sock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in server{};

    server.sin_family = AF_INET;
    server.sin_port = htons(9000);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(sock, (sockaddr*)&server, sizeof(server));

    cout << "Receiver waiting for packet...\n";

    char packet[13];

    int n = recvfrom(sock, packet, sizeof(packet), 0,
                     NULL, NULL);

    if (n != 13)
    {
        cout << "Invalid packet received!\n";
        close(sock);
        return 1;
    }

    int h[14] = {0};

    cout << "\nReceived Hamming code: ";

    for (int i = 1; i <= 13; i++)
    {
        h[i] = packet[i - 1] - '0';
        cout << h[i];
    }

    // Calculate syndrome
    int syndrome = 0;
    int parity[] = {1, 2, 4, 8};

    for (int p : parity)
    {
        int x = 0;

        for (int i = 1; i <= 12; i++)
        {
            if (i & p)
                x ^= h[i];
        }

        if (x)
            syndrome += p;
    }

    // Overall parity check
    int overall = 0;

    for (int i = 1; i <= 13; i++)
        overall ^= h[i];

    cout << "\nSyndrome: " << syndrome;

    if (syndrome == 0 && overall == 0)
    {
        cout << "\nNo error detected.\n";
    }
    else if (syndrome != 0 && overall == 1)
    {
        if (syndrome <= 12)
        {
            cout << "\nSingle-bit error at position "
                 << syndrome;

            h[syndrome] ^= 1;

            cout << "\nError corrected successfully!\n";
        }
        else
        {
            cout << "\nInvalid error position!\n";
            close(sock);
            return 1;
        }
    }
    else if (syndrome == 0 && overall == 1)
    {
        cout << "\nError in overall parity bit.\n";
        h[13] ^= 1;
        cout << "Error corrected successfully!\n";
    }
    else
    {
        cout << "\nDouble-bit error detected!\n";
        cout << "Cannot correct two-bit error.\n";
        close(sock);
        return 0;
    }

    // Extract original ASCII data
    int pos[] = {3, 5, 6, 7, 9, 10, 11, 12};

    int ascii = 0;

    for (int i = 0; i < 8; i++)
        ascii = (ascii << 1) | h[pos[i]];

    cout << "\nCorrected Hamming code: ";

    for (int i = 1; i <= 13; i++)
        cout << h[i];

    cout << "\nASCII value: " << ascii;
    cout << "\nOriginal character: " << (char)ascii << endl;

    close(sock);

    return 0;
}
