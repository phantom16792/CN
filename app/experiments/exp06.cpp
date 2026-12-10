#include <iostream>
using namespace std;

int main()
{
    int n, ws, i = 0, lost;

    cout << "Enter total number of frames: ";
    cin >> n;

    cout << "Enter window size: ";
    cin >> ws;

    while(i < n)
    {
        cout << "\nSending frames:\n";

        for(int j = i; j < i + ws && j < n; j++)
        {
            cout << "Frame " << j << " sent" << endl;
        }

        cout << "\nEnter lost frame number (-1 for no loss): ";
        cin >> lost;

        if(lost >= i && lost < i + ws && lost < n)
        {
            cout << "\nFrame " << lost << " lost!" << endl;

            cout << "Receiver discards subsequent frames." << endl;

            cout << "\nGo-Back-N: Retransmitting from Frame "
                 << lost << endl;

            for(int j = lost; j < i + ws && j < n; j++)
            {
                cout << "Retransmitting Frame " << j << endl;
            }
        }

        else
        {
            cout << "\nAll frames acknowledged successfully!" << endl;
        }

        i += ws;
    }

    cout << "\nTransmission completed!" << endl;

    return 0;
}

