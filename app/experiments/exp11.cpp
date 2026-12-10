// server code 


#include <iostream>
#include <sstream>
#include <string>
#include <cmath>
#include <winsock2.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

const int PORT = 5000;
const double PI = 3.14159265358979323846;

// Send one complete message ending with newline
bool sendLine(SOCKET s, const string& msg) {
    string data = msg + "\n";
    int sent = 0;

    while (sent < (int)data.size()) {
        int n = send(s, data.c_str() + sent,
                     (int)data.size() - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

// Receive one complete newline-terminated message
bool receiveLine(SOCKET s, string& msg) {
    msg.clear();
    char ch;

    while (true) {
        int n = recv(s, &ch, 1, 0);
        if (n <= 0) return false;
        if (ch == '\n') break;
        msg += ch;
    }
    return true;
}

string calculate(const string& request) {
    istringstream input(request);
    string operation;
    double a, b;

    input >> operation;

    if (operation == "ADD" || operation == "SUB" ||
        operation == "MUL" || operation == "DIV") {

        if (!(input >> a >> b))
            return "ERROR: Invalid operands";

        if (operation == "ADD") return to_string(a + b);
        if (operation == "SUB") return to_string(a - b);
        if (operation == "MUL") return to_string(a * b);

        if (operation == "DIV") {
            if (b == 0)
                return "ERROR: Division by zero";
            return to_string(a / b);
        }
    }

    if (operation == "SIN" || operation == "COS" ||
        operation == "TAN") {

        if (!(input >> a))
            return "ERROR: Invalid angle";

        // Convert degrees into radians
        double radians = a * PI / 180.0;

        if (operation == "SIN")
            return to_string(sin(radians));

        if (operation == "COS")
            return to_string(cos(radians));

        if (operation == "TAN") {
            if (fabs(cos(radians)) < 1e-10)
                return "ERROR: Tangent is undefined";
            return to_string(tan(radians));
        }
    }

    return "ERROR: Invalid operation";
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed\n";
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR) {
        cout << "Bind failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, 1) == SOCKET_ERROR) {
        cout << "Listen failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Calculator server listening on port "
         << PORT << "...\n";

    SOCKET clientSocket = accept(serverSocket, nullptr, nullptr);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Client connection failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected successfully!\n";

    string request;

    while (receiveLine(clientSocket, request)) {
        cout << "Received: " << request << endl;

        if (request == "EXIT")
            break;

        string result = calculate(request);
        cout << "Result: " << result << endl;

        if (!sendLine(clientSocket, result))
            break;
    }

    cout << "Client disconnected.\n";

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}


// client code 



#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

const int PORT = 5000;

bool sendLine(SOCKET s, const string& msg) {
    string data = msg + "\n";
    int sent = 0;

    while (sent < (int)data.size()) {
        int n = send(s, data.c_str() + sent,
                     (int)data.size() - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

bool receiveLine(SOCKET s, string& msg) {
    msg.clear();
    char ch;

    while (true) {
        int n = recv(s, &ch, 1, 0);
        if (n <= 0) return false;
        if (ch == '\n') break;
        msg += ch;
    }
    return true;
}

int main() {
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed\n";
        return 1;
    }

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(clientSocket, (sockaddr*)&serverAddress,
                sizeof(serverAddress)) == SOCKET_ERROR) {
        cout << "Connection failed. Start the server first.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to calculator server!\n";

    int choice;
    string request, result;
    double a, b;

    while (true) {
        cout << "\n===== TCP CALCULATOR =====\n";
        cout << "1. Arithmetic Calculator\n";
        cout << "2. Trigonometry Calculator\n";
        cout << "0. Exit\n";
        cout << "Enter choice: ";
        cin >> choice;

        if (choice == 0) {
            sendLine(clientSocket, "EXIT");
            break;
        }

        if (choice == 1) {
            int op;

            cout << "\n1. Addition\n";
            cout << "2. Subtraction\n";
            cout << "3. Multiplication\n";
            cout << "4. Division\n";
            cout << "Select operation: ";
            cin >> op;

            cout << "Enter first number: ";
            cin >> a;
            cout << "Enter second number: ";
            cin >> b;

            switch (op) {
                case 1: request = "ADD "; break;
                case 2: request = "SUB "; break;
                case 3: request = "MUL "; break;
                case 4: request = "DIV "; break;
                default:
                    cout << "Invalid operation!\n";
                    continue;
            }

            request += to_string(a) + " " + to_string(b);
        }
        else if (choice == 2) {
            int op;

            cout << "\n1. Sine\n";
            cout << "2. Cosine\n";
            cout << "3. Tangent\n";
            cout << "Select operation: ";
            cin >> op;

            cout << "Enter angle in degrees: ";
            cin >> a;

            switch (op) {
                case 1: request = "SIN "; break;
                case 2: request = "COS "; break;
                case 3: request = "TAN "; break;
                default:
                    cout << "Invalid operation!\n";
                    continue;
            }

            request += to_string(a);
        }
        else {
            cout << "Invalid choice!\n";
            continue;
        }

        if (!sendLine(clientSocket, request)) {
            cout << "Failed to send request.\n";
            break;
        }

        if (!receiveLine(clientSocket, result)) {
            cout << "Server disconnected.\n";
            break;
        }

        cout << "Result received from server: " << result << endl;
    }

    closesocket(clientSocket);
    WSACleanup();

    cout << "Client closed.\n";
    return 0;
}
