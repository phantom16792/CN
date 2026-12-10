// server code 



#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <algorithm>
#include <cstring>

#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

using namespace std;

#define PORT 5000
#define BUFFER_SIZE 1024

vector<int> clients;
mutex clientsMutex;

// Send message to all connected clients
void broadcastMessage(const string& message, int sender) {

    lock_guard<mutex> lock(clientsMutex);

    for (int client : clients) {

        if (client != sender) {
            send(client, message.c_str(), message.size(), 0);
        }
    }
}

// Handle individual client
void handleClient(int clientSocket) {

    char buffer[BUFFER_SIZE];

    while (true) {

        memset(buffer, 0, sizeof(buffer));

        int bytesReceived = recv(
            clientSocket,
            buffer,
            sizeof(buffer),
            0
        );

        if (bytesReceived <= 0) {
            break;
        }

        string message(buffer, bytesReceived);

        cout << "Client " << clientSocket
             << ": " << message << endl;

        broadcastMessage(message, clientSocket);
    }

    // Remove disconnected client
    {
        lock_guard<mutex> lock(clientsMutex);

        clients.erase(
            remove(clients.begin(), clients.end(), clientSocket),
            clients.end()
        );
    }

    cout << "Client disconnected: "
         << clientSocket << endl;

    close(clientSocket);
}

int main() {

    int serverSocket;

    struct sockaddr_in serverAddress{};

    // Create TCP socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket < 0) {
        cerr << "Socket creation failed\n";
        return 1;
    }

    int option = 1;
    setsockopt(
        serverSocket,
        SOL_SOCKET,
        SO_REUSEADDR,
        &option,
        sizeof(option)
    );

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(PORT);

    // Bind socket
    if (bind(
        serverSocket,
        (struct sockaddr*)&serverAddress,
        sizeof(serverAddress)
    ) < 0) {
        cerr << "Bind failed\n";
        close(serverSocket);
        return 1;
    }

    // Listen for clients
    if (listen(serverSocket, 10) < 0) {
        cerr << "Listen failed\n";
        close(serverSocket);
        return 1;
    }

    cout << "Chat Server Started on Port "
         << PORT << endl;

    while (true) {

        struct sockaddr_in clientAddress{};
        socklen_t clientLength = sizeof(clientAddress);

        // Accept client
        int clientSocket = accept(
            serverSocket,
            (struct sockaddr*)&clientAddress,
            &clientLength
        );

        if (clientSocket < 0) {
            cerr << "Accept failed\n";
            continue;
        }

        cout << "New client connected: "
             << inet_ntoa(clientAddress.sin_addr)
             << endl;

        {
            lock_guard<mutex> lock(clientsMutex);
            clients.push_back(clientSocket);
        }

        // Create separate thread for each client
        thread(handleClient, clientSocket).detach();
    }

    close(serverSocket);

    return 0;
}


// client code


#include <iostream>
#include <string>
#include <thread>
#include <cstring>

#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

using namespace std;

#define PORT 5000
#define BUFFER_SIZE 1024

int clientSocket;

// Receive messages from server
void receiveMessages() {

    char buffer[BUFFER_SIZE];

    while (true) {

        memset(buffer, 0, sizeof(buffer));

        int bytesReceived = recv(
            clientSocket,
            buffer,
            sizeof(buffer),
            0
        );

        if (bytesReceived <= 0) {
            cout << "\nServer disconnected.\n";
            shutdown(clientSocket, SHUT_RDWR);
            break;
        }

        cout << "\nReceived: "
             << string(buffer, bytesReceived)
             << "\nYou: " << flush;
    }
}

int main(int argc, char* argv[]) {

    if (argc != 2) {
        cout << "Usage: ./client <server-ip>\n";
        return 1;
    }

    struct sockaddr_in serverAddress{};

    // Create TCP socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket < 0) {
        cerr << "Socket creation failed\n";
        return 1;
    }

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);

    if (inet_pton(
        AF_INET,
        argv[1],
        &serverAddress.sin_addr
    ) <= 0) {
        cerr << "Invalid server IP\n";
        close(clientSocket);
        return 1;
    }

    // Connect to server
    if (connect(
        clientSocket,
        (struct sockaddr*)&serverAddress,
        sizeof(serverAddress)
    ) < 0) {
        cerr << "Connection failed\n";
        close(clientSocket);
        return 1;
    }

    cout << "Connected to Chat Server!\n";
    cout << "Type /exit to leave the chat.\n";

    // Separate thread for receiving messages
    thread receiver(receiveMessages);

    string message;

    while (getline(cin, message)) {

        if (message == "/exit") {
            break;
        }

        message += "\n";

        if (send(
            clientSocket,
            message.c_str(),
            message.size(),
            0
        ) <= 0) {
            break;
        }
    }

    shutdown(clientSocket, SHUT_RDWR);
    close(clientSocket);

    if (receiver.joinable()) {
        receiver.join();
    }

    return 0;
}
