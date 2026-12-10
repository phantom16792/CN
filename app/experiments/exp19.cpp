// server code 


#include <iostream>
#include <string>
#include <thread>
#include <vector>
#include <mutex>
#include <cstring>

#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

using namespace std;

#define PORT 5001
#define BUFFER_SIZE 1024

struct Client {
    sockaddr_in address;
};

vector<Client> clients;
mutex clientsMutex;

int serverSocket;

// Check whether a client is already registered
bool isClientRegistered(const sockaddr_in& address) {

    for (const auto& client : clients) {

        if (client.address.sin_addr.s_addr ==
                address.sin_addr.s_addr &&
            client.address.sin_port ==
                address.sin_port) {
            return true;
        }
    }

    return false;
}

// Register a new client
void registerClient(const sockaddr_in& address) {

    lock_guard<mutex> lock(clientsMutex);

    if (!isClientRegistered(address)) {

        clients.push_back({address});

        cout << "New client registered: "
             << inet_ntoa(address.sin_addr)
             << ":" << ntohs(address.sin_port)
             << endl;
    }
}

// Broadcast message to all clients except sender
void broadcastMessage(
    const string& message,
    const sockaddr_in& sender
) {

    lock_guard<mutex> lock(clientsMutex);

    for (const auto& client : clients) {

        if (client.address.sin_addr.s_addr !=
                sender.sin_addr.s_addr ||
            client.address.sin_port != sender.sin_port) {

            sendto(
                serverSocket,
                message.c_str(),
                message.size(),
                0,
                (struct sockaddr*)&client.address,
                sizeof(client.address)
            );
        }
    }
}

// Thread responsible for receiving messages
void receiveMessages() {

    char buffer[BUFFER_SIZE];

    while (true) {

        sockaddr_in clientAddress{};
        socklen_t clientLength = sizeof(clientAddress);

        memset(buffer, 0, sizeof(buffer));

        int bytesReceived = recvfrom(
            serverSocket,
            buffer,
            sizeof(buffer),
            0,
            (struct sockaddr*)&clientAddress,
            &clientLength
        );

        if (bytesReceived < 0) {
            perror("Receive failed");
            continue;
        }

        string message(buffer, bytesReceived);

        registerClient(clientAddress);

        cout << "Message from "
             << inet_ntoa(clientAddress.sin_addr)
             << ": " << message << endl;

        broadcastMessage(message, clientAddress);
    }
}

// Thread responsible for server console messages
void sendMessages() {

    string message;

    while (getline(cin, message)) {

        if (message == "/exit") {
            cout << "Server console stopped.\n";
            break;
        }

        message = "SERVER: " + message;

        lock_guard<mutex> lock(clientsMutex);

        for (const auto& client : clients) {

            sendto(
                serverSocket,
                message.c_str(),
                message.size(),
                0,
                (struct sockaddr*)&client.address,
                sizeof(client.address)
            );
        }
    }
}

int main() {

    sockaddr_in serverAddress{};

    // Create UDP socket
    serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (serverSocket < 0) {
        cerr << "Socket creation failed\n";
        return 1;
    }

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(PORT);

    // Bind socket
    if (bind(
        serverSocket,
        (struct sockaddr*)&serverAddress,
        sizeof(serverAddress)
    ) < 0) {

        perror("Bind failed");
        close(serverSocket);
        return 1;
    }

    cout << "UDP Chat Server Started!\n";
    cout << "Listening on port " << PORT << endl;
    cout << "Type /exit to stop server console.\n";

    // Separate receiving and sending threads
    thread receiver(receiveMessages);
    thread sender(sendMessages);

    sender.join();

    close(serverSocket);

    // receiver is detached because closing the socket
    // interrupts its blocking recvfrom() on Linux.
    receiver.detach();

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

#define PORT 5001
#define BUFFER_SIZE 1024

int clientSocket;
sockaddr_in serverAddress;

// Receive messages from server
void receiveMessages() {

    char buffer[BUFFER_SIZE];

    while (true) {

        memset(buffer, 0, sizeof(buffer));

        sockaddr_in senderAddress{};
        socklen_t senderLength = sizeof(senderAddress);

        int bytesReceived = recvfrom(
            clientSocket,
            buffer,
            sizeof(buffer),
            0,
            (struct sockaddr*)&senderAddress,
            &senderLength
        );

        if (bytesReceived < 0) {
            break;
        }

        cout << "\nReceived: "
             << string(buffer, bytesReceived)
             << "\nYou: " << flush;
    }
}

// Send messages to server
void sendMessages() {

    string message;

    while (getline(cin, message)) {

        if (message == "/exit") {
            break;
        }

        int sent = sendto(
            clientSocket,
            message.c_str(),
            message.size(),
            0,
            (struct sockaddr*)&serverAddress,
            sizeof(serverAddress)
        );

        if (sent < 0) {
            perror("Send failed");
            break;
        }
    }

    shutdown(clientSocket, SHUT_RDWR);
    close(clientSocket);
}

int main(int argc, char* argv[]) {

    if (argc != 2) {
        cout << "Usage: ./client <server-ip>\n";
        return 1;
    }

    // Create UDP socket
    clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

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

    cout << "UDP Chat Client Started!\n";
    cout << "Connected to server: " << argv[1] << endl;
    cout << "Type /exit to leave.\n";

    // Separate sending and receiving threads
    thread receiver(receiveMessages);
    thread sender(sendMessages);

    sender.join();

    // Unblock receiver and wait for it
    shutdown(clientSocket, SHUT_RDWR);

    if (receiver.joinable()) {
        receiver.detach();
    }

    return 0;
}
