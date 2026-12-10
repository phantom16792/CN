#include <iostream>
using namespace std;

int main()
{
    int n, seq = 0;
    char choice;

    cout << "Enter number of frames: ";
    cin >> n;

    for(int i = 1; i <= n; i++)
    {
        cout << "\nSending Frame " << seq << endl;

        cout << "Is ACK received? (y/n): ";
        cin >> choice;

        if(choice == 'y' || choice == 'Y')
        {
            cout << "ACK received successfully!" << endl;
            seq = 1 - seq;
        }
        else
        {
            cout << "ACK not received. Timeout!" << endl;
            cout << "Retransmitting Frame " << seq << endl;

            cout << "ACK received now? (y/n): ";
            cin >> choice;

            if(choice == 'y' || choice == 'Y')
            {
                cout << "ACK received successfully!" << endl;
                seq = 1 - seq;
            }
            else
            {
                cout << "Transmission failed!" << endl;
                i--;
            }
        }
    }

    cout << "\nAll frames transmitted successfully!" << endl;

    return 0;
} 
