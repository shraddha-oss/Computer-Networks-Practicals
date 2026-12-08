
#include <iostream>
#include <string>
#include <cstdlib>
#include <cstring>
#include <cstdio>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

const int PORT = 5000;

// Check whether a position is a parity position
bool isParity(int i)
{
    return i == 1 || i == 2 || i == 4 || i == 8;
}

// Convert a number into 4-bit binary
string toBinary(int n)
{
    string binary = "";

    for (int i = 0; i < 4; i++)
    {
        binary = char(n % 2 + '0') + binary;
        n = n / 2;
    }

    return binary;
}

// Check whether a position belongs to a parity group
bool inGroup(int position, int p)
{
    string binary = toBinary(position);

    if (p == 1)
        return binary[3] == '1';

    if (p == 2)
        return binary[2] == '1';

    if (p == 4)
        return binary[1] == '1';

    if (p == 8)
        return binary[0] == '1';

    return false;
}

// Generate Hamming Code
string encode(unsigned char ch, int bits)
{
    int code[13] = {};
    int total = bits + 4;
    int data = ch;

    // Insert data bits, skipping parity positions
    for (int i = 1; i <= total; i++)
    {
        if (!isParity(i))
        {
            code[i] = data % 2;
            data = data / 2;
        }
    }

    // Calculate even parity bits
    for (int p = 1; p <= 8; p *= 2)
    {
        int count = 0;

        for (int i = 1; i <= total; i++)
        {
            if (inGroup(i, p) && i != p)
            {
                if (code[i] == 1)
                    count++;
            }
        }

        code[p] = count % 2;
    }

    string result = "";

    for (int i = 1; i <= total; i++)
        result += char(code[i] + '0');

    return result;
}

// Detect and correct error
void decode(string s)
{
    int total = s.size();
    int code[13] = {};
    int error = 0;

    if ((total != 11 && total != 12) ||
        s.find_first_not_of("01") != string::npos)
    {
        cout << "Invalid Hamming Code\n";
        return;
    }

    // Convert received string into integer array
    for (int i = 1; i <= total; i++)
        code[i] = s[i - 1] - '0';

    // Check parity groups
    for (int p = 1; p <= 8; p *= 2)
    {
        int count = 0;

        for (int i = 1; i <= total; i++)
        {
            if (inGroup(i, p) && code[i] == 1)
                count++;
        }

        if (count % 2 != 0)
            error += p;
    }

    // Correct the error
    if (error == 0)
    {
        cout << "No error detected\n";
    }
    else if (error <= total)
    {
        cout << "Error detected at bit: " << error << endl;
        code[error] = 1 - code[error];
    }
    else
    {
        cout << "Cannot correct error\n";
        return;
    }

    cout << "Corrected Code: ";

    for (int i = 1; i <= total; i++)
        cout << code[i];

    // Recover original character
    int ch = 0;
    int weight = 1;

    for (int i = 1; i <= total; i++)
    {
        if (!isParity(i))
        {
            ch += code[i] * weight;
            weight *= 2;
        }
    }

    cout << "\nDecoded Character: " << char(ch) << endl;
}

// UDP Receiver
void receiver(int sock, sockaddr_in address)
{
    int opt = 1;

    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    if (::bind(sock, (struct sockaddr*)&address,
               sizeof(address)) < 0)
    {
        perror("Bind failed");
        return;
    }

    cout << "Receiver waiting on port " << PORT << "..." << endl;

    while (true)
    {
        char buffer[100];

        ssize_t n = recvfrom(sock, buffer, sizeof(buffer),
                             0, NULL, NULL);

        if (n < 0)
        {
            perror("Receiving failed");
            break;
        }

        string code(buffer, n);

        cout << "\nReceived Code: " << code << endl;

        decode(code);
    }
}

// UDP Sender
void sender(int sock, sockaddr_in address,
            unsigned char ch, int bits, int error)
{
    string code = encode(ch, bits);

    cout << "\nCharacter: " << ch << endl;
    cout << "Data Bits: " << bits << endl;
    cout << "Original Code: " << code << endl;

    // Introduce a single-bit error if requested
    if (error > 0)
    {
        code[error - 1] = (code[error - 1] == '0') ? '1' : '0';

        cout << "Error Position: " << error << endl;
    }

    cout << "Sending Code: " << code << endl;

    ssize_t sent = sendto(sock, code.c_str(), code.size(), 0,
                          (struct sockaddr*)&address,
                          sizeof(address));

    if (sent < 0)
        perror("Sending failed");
    else
        cout << "Packet sent successfully\n";
}

// Main function
int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        cout << "Usage:\n";
        cout << "./hamming recv\n";
        cout << "./hamming send\n";
        return 1;
    }

    string mode = argv[1];

    // Create UDP socket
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

    if (mode == "recv")
    {
        receiver(sock, address);
    }
    else if (mode == "send")
    {
        unsigned char ch;
        int bits, error;

        cout << "Enter a character: ";
        cin >> ch;

        cout << "Enter number of data bits (7 or 8): ";
        cin >> bits;

        if (bits != 7 && bits != 8)
        {
            cout << "Invalid number of bits!\n";
            close(sock);
            return 1;
        }

        cout << "Enter error position (0 for no error): ";
        cin >> error;

        int total = bits + 4;

        if (error < 0 || error > total)
        {
            cout << "Invalid error position! Enter 0 to "
                 << total << ".\n";
            close(sock);
            return 1;
        }

        sender(sock, address, ch, bits, error);
    }
    else
    {
        cout << "Invalid command. Use send or recv.\n";
    }

    close(sock);

    return 0;
}
