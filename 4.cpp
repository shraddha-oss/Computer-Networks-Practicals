
#include <iostream>
#include <string>
#include <cstring>
#include <cstdio>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

const int PORT = 5001;

// Check whether input contains only binary digits
bool isBinary(string s)
{
    for (char c : s)
    {
        if (c != '0' && c != '1')
            return false;
    }
    return true;
}

// Perform CRC modulo-2 division
string divideCRC(string data, string generator)
{
    string temp = data;
    int n = generator.length();

    for (int i = 0; i <= (int)temp.length() - n; i++)
    {
        if (temp[i] == '1')
        {
            for (int j = 0; j < n; j++)
            {
                temp[i + j] =
                    (temp[i + j] == generator[j]) ? '0' : '1';
            }
        }
    }

    return temp.substr(temp.length() - n + 1);
}

// Sender
void sender(int sock, sockaddr_in address)
{
    string data, generator;
    int error;

    cout << "Enter data bits: ";
    cin >> data;

    cout << "Enter generator polynomial (binary): ";
    cin >> generator;

    if (!isBinary(data) || !isBinary(generator) ||
        generator.length() < 2 || generator[0] != '1' ||
        generator.back() != '1')
    {
        cout << "Invalid binary data or generator!\n";
        return;
    }

    if (data.length() > 200 || generator.length() > 16)
    {
        cout << "Input is too long!\n";
        return;
    }

    // Append zeros to data
    string appended = data + string(generator.length() - 1, '0');

    // Calculate CRC remainder
    string remainder = divideCRC(appended, generator);

    // Create transmitted codeword
    string codeword = data + remainder;

    cout << "\nOriginal Data: " << data << endl;
    cout << "CRC Remainder: " << remainder << endl;
    cout << "Codeword: " << codeword << endl;

    cout << "Enter error position (0 for no error): ";
    cin >> error;

    if (error < 0 || error > (int)codeword.length())
    {
        cout << "Invalid error position!\n";
        return;
    }

    // Introduce an error if requested
    if (error > 0)
    {
        int index = error - 1;

        codeword[index] =
            (codeword[index] == '0') ? '1' : '0';

        cout << "Error introduced at bit: " << error << endl;
    }

    cout << "Sending Codeword: " << codeword << endl;

    // Send generator and codeword together
    string packet = generator + "|" + codeword;

    ssize_t sent = sendto(sock, packet.c_str(), packet.size(), 0,
                          (struct sockaddr*)&address,
                          sizeof(address));

    if (sent < 0)
        perror("Sending failed");
    else
        cout << "Packet sent successfully!\n";
}

// Receiver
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

    cout << "CRC Receiver waiting on port " << PORT << "...\n";

    while (true)
    {
        char buffer[512];

        ssize_t n = recvfrom(sock, buffer, sizeof(buffer),
                             0, NULL, NULL);

        if (n < 0)
        {
            perror("Receiving failed");
            break;
        }

        string packet(buffer, n);

        size_t separator = packet.find('|');

        if (separator == string::npos)
        {
            cout << "Invalid packet!\n";
            continue;
        }

        string generator = packet.substr(0, separator);
        string codeword = packet.substr(separator + 1);

        cout << "\nReceived Codeword: " << codeword << endl;
        cout << "Generator: " << generator << endl;

        if (!isBinary(generator) || !isBinary(codeword) ||
            generator.length() < 2 ||
            generator[0] != '1' || generator.back() != '1' ||
            codeword.length() < generator.length() - 1)
        {
            cout << "Invalid packet data!\n";
            continue;
        }

        // Check CRC remainder
        string remainder = divideCRC(codeword, generator);

        cout << "CRC Remainder at Receiver: " << remainder << endl;

        bool errorDetected = false;

        for (char c : remainder)
        {
            if (c != '0')
            {
                errorDetected = true;
                break;
            }
        }

        if (errorDetected)
            cout << "Error detected in received data!\n";
        else
            cout << "No error detected. Data received correctly!\n";
    }
}

// Main
int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        cout << "Usage:\n";
        cout << "./crc recv\n";
        cout << "./crc send\n";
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
        cout << "Invalid command! Use send or recv.\n";

    close(sock);

    return 0;
}
