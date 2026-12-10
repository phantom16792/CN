// server code 


#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <cstdint>
#include <string>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

bool receiveAll(SOCKET s, char* data, int size)
{
    int received = 0;

    while(received < size)
    {
        int n = recv(s, data + received, size - received, 0);

        if(n <= 0)
            return false;

        received += n;
    }

    return true;
}

bool sendAll(SOCKET s, const char* data, int size)
{
    int sent = 0;

    while(sent < size)
    {
        int n = send(s, data + sent, size - sent, 0);

        if(n <= 0)
            return false;

        sent += n;
    }

    return true;
}

bool receiveString(SOCKET s, string& str)
{
    uint32_t length;

    if(!receiveAll(s, (char*)&length, 4))
        return false;

    length = ntohl(length);

    if(length > 10000)
        return false;

    str.resize(length);

    return length == 0 ||
           receiveAll(s, &str[0], length);
}

bool sendString(SOCKET s, const string& str)
{
    uint32_t length = htonl((uint32_t)str.size());

    return sendAll(s, (char*)&length, 4) &&
           sendAll(s, str.data(), (int)str.size());
}

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2), &wsa);

    SOCKET serverSocket, clientSocket;
    sockaddr_in server, client;

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(5000);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&server, sizeof(server));

    listen(serverSocket, 1);

    cout << "Server waiting for client..." << endl;

    int len = sizeof(client);

    clientSocket = accept(
        serverSocket,
        (sockaddr*)&client,
        &len
    );

    cout << "Client connected!" << endl;

    // PART A: HELLO EXCHANGE

    string message;

    if(!receiveString(clientSocket, message))
        return 1;

    cout << "Client says: " << message << endl;

    sendString(clientSocket, "Hello from Server!");

    // PART B: FILE RECEIVING

    string filename;

    if(!receiveString(clientSocket, filename))
        return 1;

    uint32_t fileSize;

    if(!receiveAll(clientSocket, (char*)&fileSize, 4))
        return 1;

    fileSize = ntohl(fileSize);

    cout << "\nReceiving file: " << filename << endl;
    cout << "File size: " << fileSize << " bytes" << endl;

    ofstream file("received_" + filename, ios::binary);

    if(!file)
    {
        sendString(clientSocket, "File creation failed!");
        return 1;
    }

    char buffer[4096];
    uint32_t remaining = fileSize;

    while(remaining > 0)
    {
        int chunk = (remaining > sizeof(buffer))
                    ? sizeof(buffer) : remaining;

        if(!receiveAll(clientSocket, buffer, chunk))
        {
            file.close();
            return 1;
        }

        file.write(buffer, chunk);
        remaining -= chunk;
    }

    file.close();

    sendString(clientSocket, "File received successfully!");

    cout << "File transfer completed!" << endl;

    closesocket(clientSocket);
    closesocket(serverSocket);

    WSACleanup();

    return 0;
}



// client code 


#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdint>
#include <string>
#include <limits>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

bool receiveAll(SOCKET s, char* data, int size)
{
    int received = 0;

    while(received < size)
    {
        int n = recv(s, data + received, size - received, 0);

        if(n <= 0)
            return false;

        received += n;
    }

    return true;
}

bool sendAll(SOCKET s, const char* data, int size)
{
    int sent = 0;

    while(sent < size)
    {
        int n = send(s, data + sent, size - sent, 0);

        if(n <= 0)
            return false;

        sent += n;
    }

    return true;
}

bool sendString(SOCKET s, const string& str)
{
    uint32_t length = htonl((uint32_t)str.size());

    return sendAll(s, (char*)&length, 4) &&
           sendAll(s, str.data(), (int)str.size());
}

bool receiveString(SOCKET s, string& str)
{
    uint32_t length;

    if(!receiveAll(s, (char*)&length, 4))
        return false;

    length = ntohl(length);

    if(length > 10000)
        return false;

    str.resize(length);

    return length == 0 ||
           receiveAll(s, &str[0], length);
}

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2), &wsa);

    SOCKET clientSocket;
    sockaddr_in server;

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(5000);

    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    if(connect(clientSocket, (sockaddr*)&server,
               sizeof(server)) == SOCKET_ERROR)
    {
        cout << "Connection failed!" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server!" << endl;

    // PART A: HELLO EXCHANGE

    sendString(clientSocket, "Hello from Client!");

    string reply;

    if(!receiveString(clientSocket, reply))
        return 1;

    cout << "Server says: " << reply << endl;

    // PART B: FILE TRANSFER

    string path;

    cout << "\nEnter file path to send: ";
    getline(cin >> ws, path);

    ifstream file(path, ios::binary | ios::ate);

    if(!file)
    {
        cout << "Cannot open file!" << endl;
        return 1;
    }

    uint64_t size = (uint64_t)file.tellg();

    if(size > UINT32_MAX)
    {
        cout << "File must be smaller than 4 GB." << endl;
        return 1;
    }

    file.seekg(0);

    size_t pos = path.find_last_of("\\/");
    string filename = path.substr(pos == string::npos ? 0 : pos + 1);

    if(!sendString(clientSocket, filename))
        return 1;

    uint32_t fileSize = htonl((uint32_t)size);

    if(!sendAll(clientSocket, (char*)&fileSize, 4))
        return 1;

    char buffer[4096];

    while(file)
    {
        file.read(buffer, sizeof(buffer));

        int count = (int)file.gcount();

        if(count > 0 && !sendAll(clientSocket, buffer, count))
            return 1;
    }

    file.close();

    if(!receiveString(clientSocket, reply))
        return 1;

    cout << "\nServer response: " << reply << endl;

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}