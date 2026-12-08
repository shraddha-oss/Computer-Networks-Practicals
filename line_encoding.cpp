
#include <iostream>
#include <vector>
#include <string>
using namespace std;

// Function to display waveform
void displayWaveform(string bits, vector<int> signal)
{
    const int width = 4;

    vector<string> graph(5, string(signal.size() * width + 1, ' '));

    // Get row according to voltage level
    auto getRow = [](int level)
    {
        if (level == 1)
            return 0;
        else if (level == 0)
            return 2;
        else
            return 4;
    };

    for (int i = 0; i < (int)signal.size(); i++)
    {
        int y = getRow(signal[i]);
        int start = i * width;

        // Draw horizontal line
        for (int x = start; x <= start + width; x++)
            graph[y][x] = '-';

        // Draw vertical transition
        if (i > 0 && signal[i - 1] != signal[i])
        {
            int previousRow = getRow(signal[i - 1]);
            int currentRow = getRow(signal[i]);

            int startRow, endRow;

            if (previousRow < currentRow)
            {
                startRow = previousRow;
                endRow = currentRow;
            }
            else
            {
                startRow = currentRow;
                endRow = previousRow;
            }

            for (int r = startRow; r <= endRow; r++)
                graph[r][start] = '|';
        }
    }

    cout << "\nBits: ";
    for (char bit : bits)
        cout << bit << "   ";

    cout << "\n\n";
    cout << "+V  " << graph[0] << endl;
    cout << "    " << graph[1] << endl;
    cout << "0V  " << graph[2] << endl;
    cout << "    " << graph[3] << endl;
    cout << "-V  " << graph[4] << endl;
}

// 1. Unipolar NRZ
vector<int> unipolarNRZ(string bits)
{
    vector<int> signal;

    for (char bit : bits)
    {
        int level;

        if (bit == '1')
            level = 1;
        else
            level = 0;

        signal.push_back(level);
        signal.push_back(level);
    }

    return signal;
}

// 2. Polar NRZ
// 0 = +V, 1 = -V
vector<int> polarNRZ(string bits)
{
    vector<int> signal;

    for (char bit : bits)
    {
        int level;

        if (bit == '0')
            level = 1;
        else
            level = -1;

        signal.push_back(level);
        signal.push_back(level);
    }

    return signal;
}

// 3A. NRZ-L
// 0 = +V, 1 = -V
vector<int> NRZL(string bits)
{
    vector<int> signal;

    for (char bit : bits)
    {
        int level;

        if (bit == '0')
            level = 1;
        else
            level = -1;

        signal.push_back(level);
        signal.push_back(level);
    }

    return signal;
}

// 3B. NRZ-I
// 1 = transition, 0 = no transition
vector<int> NRZI(string bits)
{
    vector<int> signal;
    int level = -1;

    for (char bit : bits)
    {
        if (bit == '1')
            level = -level;

        signal.push_back(level);
        signal.push_back(level);
    }

    return signal;
}

// 4. Bipolar Encoding (AMI)
// 0 = 0V, 1 = alternating +V and -V
vector<int> bipolarAMI(string bits)
{
    vector<int> signal;
    int level = 1;

    for (char bit : bits)
    {
        if (bit == '0')
        {
            signal.push_back(0);
            signal.push_back(0);
        }
        else
        {
            signal.push_back(level);
            signal.push_back(level);

            level = -level;
        }
    }

    return signal;
}

// 5. Manchester
// 0 = +V to -V
// 1 = -V to +V
vector<int> manchester(string bits)
{
    vector<int> signal;

    for (char bit : bits)
    {
        if (bit == '0')
        {
            signal.push_back(1);
            signal.push_back(-1);
        }
        else
        {
            signal.push_back(-1);
            signal.push_back(1);
        }
    }

    return signal;
}

// 6. Differential Manchester
// Every bit has a middle transition
// 0 = transition at beginning
// 1 = no transition at beginning
vector<int> differentialManchester(string bits)
{
    vector<int> signal;
    int level = 1;

    for (char bit : bits)
    {
        if (bit == '0')
            level = -level;

        signal.push_back(level);

        level = -level;

        signal.push_back(level);
    }

    return signal;
}

int main()
{
    string bits;
    int choice;

    cout << "===== LINE ENCODING TECHNIQUES =====\n";
    cout << "Enter binary data: ";
    cin >> bits;

    // Validate binary input
    for (char bit : bits)
    {
        if (bit != '0' && bit != '1')
        {
            cout << "Invalid input! Enter only 0s and 1s.\n";
            return 0;
        }
    }

    do
    {
        cout << "\n========== MENU ==========\n";
        cout << "1. Unipolar NRZ\n";
        cout << "2. Polar NRZ\n";
        cout << "3. NRZ and NRZ Inverted\n";
        cout << "4. Bipolar Encoding (AMI)\n";
        cout << "5. Manchester\n";
        cout << "6. Differential Manchester\n";
        cout << "0. Exit\n";

        cout << "Enter your choice: ";
        cin >> choice;

        switch (choice)
        {
            case 1:
                cout << "\nUnipolar NRZ\n";
                displayWaveform(bits, unipolarNRZ(bits));
                break;

            case 2:
                cout << "\nPolar NRZ\n";
                displayWaveform(bits, polarNRZ(bits));
                break;

            case 3:
                cout << "\nNRZ-L\n";
                displayWaveform(bits, NRZL(bits));

                cout << "\nNRZ-I\n";
                displayWaveform(bits, NRZI(bits));
                break;

            case 4:
                cout << "\nBipolar Encoding (AMI)\n";
                displayWaveform(bits, bipolarAMI(bits));
                break;

            case 5:
                cout << "\nManchester Encoding\n";
                displayWaveform(bits, manchester(bits));
                break;

            case 6:
                cout << "\nDifferential Manchester Encoding\n";
                displayWaveform(bits, differentialManchester(bits));
                break;

            case 0:
                cout << "Program terminated.\n";
                break;

            default:
                cout << "Invalid choice! Try again.\n";
        }

    } while (choice != 0);

    return 0;
}
