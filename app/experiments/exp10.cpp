
// server.cpp

#include <iostream>
#include <winsock2.h>
#include <cstring>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa;
    SOCKET serverSocket, clientSocket;
    sockaddr_in serverAddress, clientAddress;
    char buffer[1024];

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed!\n";
        return 1;
    }

    // Create socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed!\n";
        WSACleanup();
        return 1;
    }

    // Configure server address
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(8080);

    // Bind socket
    if (bind(serverSocket, (sockaddr*)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR) {
        cout << "Bind failed!\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Listen for clients
    listen(serverSocket, 5);

    cout << "Server is listening on port 8080...\n";

    int clientSize = sizeof(clientAddress);

    // Accept client
    clientSocket = accept(serverSocket,
                          (sockaddr*)&clientAddress,
                          &clientSize);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Accept failed!\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected successfully!\n";

    // Communicate with client
    while (true) {
        memset(buffer, 0, sizeof(buffer));

        int bytesReceived = recv(clientSocket, buffer,
                                 sizeof(buffer) - 1, 0);

        if (bytesReceived <= 0) {
            cout << "Client disconnected.\n";
            break;
        }

        buffer[bytesReceived] = '\0';

        cout << "\nMessage from Client: " << buffer << endl;

        if (strcmp(buffer, "exit") == 0) {
            cout << "Client requested to exit.\n";
            break;
        }

        const char* response = "Hello Client! Message received.";

        send(clientSocket, response,
             strlen(response), 0);

        cout << "Response sent to client.\n";
    }

    // Close sockets
    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}

// client.cpp


#include <iostream>
#include <winsock2.h>
#include <cstring>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in serverAddress;
    char buffer[1024];

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed!\n";
        return 1;
    }

    // Create socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed!\n";
        WSACleanup();
        return 1;
    }

    // Configure server address
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect to server
    if (connect(clientSocket,
                (sockaddr*)&serverAddress,
                sizeof(serverAddress)) == SOCKET_ERROR) {
        cout << "Connection failed! Start the server first.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server successfully!\n";

    int choice;

    do {
        cout << "\n===== TCP CLIENT MENU =====\n";
        cout << "1. Send Hello Message\n";
        cout << "2. Exit\n";
        cout << "Enter choice: ";

        cin >> choice;

        if (choice == 1) {
            const char* message = "Hello Server!";

            send(clientSocket, message,
                 strlen(message), 0);

            memset(buffer, 0, sizeof(buffer));

            int bytesReceived = recv(clientSocket, buffer,
                                     sizeof(buffer) - 1, 0);

            if (bytesReceived <= 0) {
                cout << "Server disconnected.\n";
                break;
            }

            buffer[bytesReceived] = '\0';

            cout << "Server Response: " << buffer << endl;
        }
        else if (choice == 2) {
            const char* message = "exit";

            send(clientSocket, message,
                 strlen(message), 0);

            cout << "Disconnecting from server...\n";
        }
        else {
            cout << "Invalid choice!\n";
        }

    } while (choice != 2);

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
// start server
//  g++ 10client.cpp -o 10client -lws2_32
// .\10client