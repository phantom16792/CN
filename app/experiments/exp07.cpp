#include <iostream>
using namespace std;

int main()
{
    int n, ws, lost;

    cout << "Enter total number of frames: ";
    cin >> n;

    cout << "Enter window size: ";
    cin >> ws;

    int ack[100] = {0};

    for(int i = 0; i < n; i += ws)
    {
        int end = (i + ws < n) ? i + ws : n;

        cout << "\nSending frames:\n";

        for(int j = i; j < end; j++)
            cout << "Frame " << j << " sent" << endl;

        for(int j = i; j < end; j++)
        {
            cout << "\nWas ACK received for Frame "
                 << j << "? (1/0): ";
            cin >> ack[j];
        }

        cout << "\nChecking acknowledgements...\n";

        for(int j = i; j < end; j++)
        {
            if(ack[j] == 0)
            {
                cout << "\nFrame " << j << " not acknowledged!" << endl;
                cout << "Retransmitting Frame " << j << endl;

                cout << "ACK received now? (1/0): ";
                cin >> ack[j];
            }
        }

        cout << "\nWindow status:\n";

        for(int j = i; j < end; j++)
        {
            if(ack[j] == 1)
                cout << "Frame " << j << " acknowledged" << endl;
            else
                cout << "Frame " << j << " still pending" << endl;
        }
    }

    cout << "\nTransmission completed!" << endl;

    return 0;
}

