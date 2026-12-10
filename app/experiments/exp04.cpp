#include <iostream>
using namespace std;

string divide(string data, string gen)
{
    int n = gen.size();

    for(int i=0; i<=data.size()-n; i++)
    {
        if(data[i] == '1')
        {
            for(int j=0; j<n; j++)
                data[i+j] = (data[i+j] == gen[j]) ? '0' : '1';
        }
    }

    return data.substr(data.size()-n+1);
}

int main()
{
    string data, gen;

    cout << "Enter data: ";
    cin >> data;

    cout << "Enter generator: ";
    cin >> gen;

    string temp = data + string(gen.size()-1, '0');

    string rem = divide(temp, gen);

    string code = data + rem;

    cout << "\nTransmitted Code: " << code;

    // Receiver
    string received = code;

    cout << "\nEnter received data (or use transmitted code): ";
    cin >> received;

    string check = divide(received, gen);

    if(check.find('1') == string::npos)
        cout << "\nNo error detected!";
    else
        cout << "\nError detected! Retransmission required.";

    return 0;
}
 