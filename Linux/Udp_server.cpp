#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>

using namespace std;

int main()
{
    char* ip = "127.0.0.1";
    int port = 8080;

    int serverSocket = socket(AF_INET, SOCK_DGRAM, 0); // af_inet-> ipv4 or ipv6, sock_dgram-> udp, 0-> default protocol
    if (serverSocket < 0)
    {
        cout << "Failed to create socket." << endl;
        return 1;
    }

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET; 
    serverAddress.sin_port = htons(port);
    serverAddress.sin_addr.s_addr = INADDR_ANY; // Listen on all available interfaces

    if (bind(serverSocket, (struct sockaddr*)&serverAddress, sizeof(serverAddress)) < 0)
    {
        cout << "Failed to bind socket." << endl;
        close(serverSocket);
        return 1;
    }

    cout << "UDP server is listening on " << ip << ":" << port << endl;
    
}