
#include <iostream>
#include <string>
#include <cstring>
#include <cmath>
#include <sstream>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

const int PORT = 5006;

// Send complete message
bool sendAll(int sock, const string& msg)
{
    size_t sent = 0;

    while (sent < msg.size())
    {
        ssize_t n = send(sock, msg.c_str() + sent,
                         msg.size() - sent, 0);

        if (n <= 0)
            return false;

        sent += n;
    }

    return true;
}

// Receive one line
bool receiveLine(int sock, string& msg)
{
    msg.clear();
    char ch;

    while (true)
    {
        ssize_t n = recv(sock, &ch, 1, 0);

        if (n <= 0)
            return false;

        if (ch == '\n')
            return true;

        msg += ch;
    }
}

// Perform calculation
string calculate(string request)
{
    stringstream ss(request);

    string operation;
    double a, b;

    ss >> operation;

    if (operation == "sin" || operation == "cos" ||
        operation == "tan")
    {
        if (!(ss >> a))
            return "Invalid input";

        double radians = a * M_PI / 180.0;

        if (operation == "sin")
            return to_string(sin(radians));

        if (operation == "cos")
            return to_string(cos(radians));

        if (fabs(cos(radians)) < 1e-10)
            return "Undefined";

        return to_string(tan(radians));
    }

    if (!(ss >> a >> b))
        return "Invalid input";

    if (operation == "add")
        return to_string(a + b);

    if (operation == "subtract")
        return to_string(a - b);

    if (operation == "multiply")
        return to_string(a * b);

    if (operation == "divide")
    {
        if (b == 0)
            return "Division by zero not allowed";

        return to_string(a / b);
    }

    return "Invalid operation";
}

// Server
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

    cout << "Calculator Server waiting..." << endl;

    int clientSock = accept(serverSock, nullptr, nullptr);

    if (clientSock < 0)
    {
        perror("Accept failed");
        close(serverSock);
        return;
    }

    cout << "Client connected!" << endl;

    string request;

    while (receiveLine(clientSock, request))
    {
        if (request == "exit")
            break;

        cout << "Received: " << request << endl;

        string result = calculate(request) + "\n";

        sendAll(clientSock, result);

        cout << "Result sent: " << result;
    }

    cout << "Client disconnected." << endl;

    close(clientSock);
    close(serverSock);
}

// Client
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

    cout << "Connected to Calculator Server!" << endl;

    while (true)
    {
        cout << "\nChoose operation:" << endl;
        cout << "1. Addition" << endl;
        cout << "2. Subtraction" << endl;
        cout << "3. Multiplication" << endl;
        cout << "4. Division" << endl;
        cout << "5. Sine" << endl;
        cout << "6. Cosine" << endl;
        cout << "7. Tangent" << endl;
        cout << "0. Exit" << endl;

        int choice;
        cout << "Enter choice: ";
        cin >> choice;

        if (choice == 0)
        {
            sendAll(sock, "exit\n");
            break;
        }

        string operation;
        double a, b;

        switch (choice)
        {
            case 1: operation = "add"; break;
            case 2: operation = "subtract"; break;
            case 3: operation = "multiply"; break;
            case 4: operation = "divide"; break;
            case 5: operation = "sin"; break;
            case 6: operation = "cos"; break;
            case 7: operation = "tan"; break;

            default:
                cout << "Invalid choice!" << endl;
                continue;
        }

        string request;

        if (choice >= 5)
        {
            cout << "Enter angle in degrees: ";
            cin >> a;

            request = operation + " " + to_string(a) + "\n";
        }
        else
        {
            cout << "Enter two numbers: ";
            cin >> a >> b;

            request = operation + " " +
                      to_string(a) + " " +
                      to_string(b) + "\n";
        }

        if (!sendAll(sock, request))
        {
            cout << "Sending failed." << endl;
            break;
        }

        string result;

        if (!receiveLine(sock, result))
        {
            cout << "Server disconnected." << endl;
            break;
        }

        cout << "Result from server: " << result << endl;
    }

    close(sock);
}

int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        cout << "Usage:" << endl;
        cout << "./TCP_Calculator recv" << endl;
        cout << "./TCP_Calculator send" << endl;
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
