#include <iostream>
using namespace std;

int main()
{
    int a[8] = {0};

    cout << "Enter 4 data bits: ";
    cin >> a[3] >> a[5] >> a[6] >> a[7];

    // Calculate parity bits (even parity)
    a[1] = a[3] ^ a[5] ^ a[7];
    a[2] = a[3] ^ a[6] ^ a[7];
    a[4] = a[5] ^ a[6] ^ a[7];

    cout << "\nTransmitted code: ";
    for(int i = 1; i <= 7; i++)
        cout << a[i];

    // Simulate an error
    int pos;
    cout << "\nEnter error position (0 for no error): ";
    cin >> pos;

    if(pos >= 1 && pos <= 7)
        a[pos] ^= 1;

    // Calculate syndrome
    int s1 = a[1] ^ a[3] ^ a[5] ^ a[7];
    int s2 = a[2] ^ a[3] ^ a[6] ^ a[7];
    int s4 = a[4] ^ a[5] ^ a[6] ^ a[7];

    int error = s1 + s2 * 2 + s4 * 4;

    if(error == 0)
        cout << "\nNo error detected!";
    else
    {
        cout << "\nError detected at position: " << error;
        a[error] ^= 1;
        cout << "\nError corrected!";
    }

    cout << "\nCorrected code: ";
    for(int i = 1; i <= 7; i++)
        cout << a[i];

    cout << endl;
    return 0;
} 