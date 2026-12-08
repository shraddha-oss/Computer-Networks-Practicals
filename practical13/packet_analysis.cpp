
#include <iostream>
#include <string>
using namespace std;

int main()
{
    int choice;

    cout << "PACKET ANALYSIS PROGRAM\n";
    cout << "1. Ethernet Header\n";
    cout << "2. IP Header\n";
    cout << "3. TCP Header\n";
    cout << "4. UDP Header\n";

    cout << "\nEnter your choice: ";
    cin >> choice;

    switch(choice)
    {
        case 1:
            cout << "\nETHERNET HEADER\n";
            cout << "Destination MAC : 6 bytes\n";
            cout << "Source MAC      : 6 bytes\n";
            cout << "Type            : 2 bytes\n";
            cout << "Total Size      : 14 bytes\n";
            break;

        case 2:
            cout << "\nIP HEADER\n";
            cout << "Version         : 4 bits\n";
            cout << "Header Length   : 4 bits\n";
            cout << "Total Length    : 16 bits\n";
            cout << "TTL             : 8 bits\n";
            cout << "Protocol        : 8 bits\n";
            cout << "Source IP       : 32 bits\n";
            cout << "Destination IP  : 32 bits\n";
            cout << "Minimum Size    : 20 bytes\n";
            break;

        case 3:
            cout << "\nTCP HEADER\n";
            cout << "Source Port      : 16 bits\n";
            cout << "Destination Port : 16 bits\n";
            cout << "Sequence Number  : 32 bits\n";
            cout << "Acknowledgment   : 32 bits\n";
            cout << "Flags            : 6 or more control bits\n";
            cout << "Window Size      : 16 bits\n";
            cout << "Minimum Size     : 20 bytes\n";
            break;

        case 4:
            cout << "\nUDP HEADER\n";
            cout << "Source Port      : 16 bits\n";
            cout << "Destination Port : 16 bits\n";
            cout << "Length           : 16 bits\n";
            cout << "Checksum         : 16 bits\n";
            cout << "Header Size      : 8 bytes\n";
            break;

        default:
            cout << "Invalid choice!";
    }

    return 0;
}
