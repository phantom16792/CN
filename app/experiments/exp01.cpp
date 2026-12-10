#include <iostream>
#include <vector>
using namespace std;

// void draw(vector<int> v)
// {
//     for(int y=5; y>=-5; y-=5)
//     {
//         if(y == 5) cout << "+5 |";
//         else if(y == 0) cout << " 0 |";
//         else cout << "-5 |";

//         for(int i=0; i<v.size(); i++)
//         {
//             if(v[i] == y)
//                 cout << "------";
//             else
//                 cout << "      ";

//             if(i < v.size()-1 && v[i] != v[i+1])
//                 cout << "|";
//             else
//                 cout << " ";
//         }
//         cout << endl;
//     }

//     cout << "    ";
//     for(int i=0; i<v.size(); i++)
//         cout << "------";
//     cout << " Time\n\n";
// }
void draw(vector<int> v)
{
    int n = v.size();
    int w = 6;

    int levels[] = {5, 0, -5};

    for(int r=0; r<3; r++)
    {
        if(r==0) cout << "+5 |";
        else if(r==1) cout << " 0 |";
        else cout << "-5 |";

        string line(n*w, ' ');

        // Horizontal lines
        for(int i=0; i<n; i++)
        {
            if(v[i] == levels[r])
                for(int j=i*w; j<(i+1)*w; j++)
                    line[j] = '-';
        }

        // Vertical transitions
        for(int i=0; i<n-1; i++)
        {
            int a = (v[i] == 5) ? 0 : (v[i] == 0) ? 1 : 2;
            int b = (v[i+1] == 5) ? 0 : (v[i+1] == 0) ? 1 : 2;

            if(r >= min(a,b) && r <= max(a,b))
                line[(i+1)*w-1] = '|';
        }

        cout << line << endl;
    }

    cout << "    ";
    for(int i=0; i<n*w; i++)
        cout << "-";
    cout << endl << "    ";

    for(int i=0; i<n; i++)
        cout << "  " << i << "   ";

    cout << "\n    Time\n\n";
}

int main()
{
    int n, a[100];
    cout << "Enter number of bits: ";
    cin >> n;

    cout << "Enter bits: ";
    for(int i=0; i<n; i++)
    {
        char b;
        cin >> b;
        a[i] = b-'0';
    }

    vector<int> v;
    int level = 1;

    // Unipolar NRZ
    cout << "\nUnipolar NRZ\n";
    for(int i=0; i<n; i++)
        v.push_back(a[i] ? 5 : 0);
    draw(v);

    // Polar NRZ-L
    v.clear();
    cout << "Polar NRZ-L\n";
    for(int i=0; i<n; i++)
        v.push_back(a[i] ? -5 : 5);
    draw(v);

    // Polar NRZ-I
    v.clear();
    level = 1;
    cout << "Polar NRZ-I\n";
    for(int i=0; i<n; i++)
    {
        if(a[i]) level = -level;
        v.push_back(level*5);
    }
    draw(v);

    // Bipolar AMI
    v.clear();
    level = 1;
    cout << "Bipolar AMI\n";
    for(int i=0; i<n; i++)
    {
        if(a[i])
        {
            v.push_back(level*5);
            level = -level;
        }
        else v.push_back(0);
    }
    draw(v);

    // Manchester
    v.clear();
    cout << "Manchester\n";
    for(int i=0; i<n; i++)
    {
        v.push_back(a[i] ? -5 : 5);
        v.push_back(a[i] ? 5 : -5);
    }
    draw(v);

    // Differential Manchester
    v.clear();
    level = 1;
    cout << "Differential Manchester\n";
    for(int i=0; i<n; i++)
    {
        if(a[i] == 0) level = -level;
        v.push_back(level*5);
        level = -level;
        v.push_back(level*5);
    }
    draw(v);

    return 0;
}
 