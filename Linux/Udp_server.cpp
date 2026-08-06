#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <atomic>
#include <cerrno>
#include <cstring>
#include <iostream>
#include <thread>

using namespace std;

atomic<bool> running(true);

void sendMessageThread(atomic<bool>& running, int serverSocket,
                       sockaddr_in clientAddress, socklen_t clientLength)
{
    while (running)
    {
        char ch[1024];
        cout << "Send to the client: " << flush;
        cin.getline(ch, sizeof(ch));

        if (!cin)
        {
            running = false;
            break;
        }

        ssize_t sendResult = sendto(serverSocket, ch, strlen(ch), 0,
                                    (sockaddr *)&clientAddress,
                                    clientLength);
        if (sendResult < 0)
        {
            cout << "Failed to send message: " << strerror(errno) << endl;
            running = false;
            break;
        }

        if (strcmp(ch, "exit") == 0)
        {
            running = false;
            break;
        }
    }
}

void receiveMessageThread(atomic<bool>& running, int serverSocket)
{
    while (running)
    {
        char ch[1024];
        sockaddr_in clientAddress{};
        socklen_t clientLength = sizeof(clientAddress);

        ssize_t recvResult = recvfrom(serverSocket, ch, sizeof(ch) - 1, 0,
                                      (sockaddr *)&clientAddress,
                                      &clientLength);
        if (recvResult < 0)
        {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
            {
                continue;
            }

            cout << "Failed to receive message: " << strerror(errno) << endl;
            running = false;
            break;
        }

        ch[recvResult] = '\0';
        cout << "\nClient: " << ch << endl;

        if (strcmp(ch, "exit") == 0)
        {
            cout << "Client ended the connection." << endl;
            running = false;
            break;
        }
    }
}

int main()
{
    int port = 8080;

    int serverSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (serverSocket < 0)
    {
        cout << "Failed to create socket: " << strerror(errno) << endl;
        return 1;
    }

    int opt = 1;
    if (setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    {
        cout << "Failed to set socket option: " << strerror(errno) << endl;
        close(serverSocket);
        return 1;
    }

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(port);
    serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(serverSocket, (sockaddr *)&serverAddress, sizeof(serverAddress)) < 0)
    {
        cout << "Failed to bind socket: " << strerror(errno) << endl;
        close(serverSocket);
        return 1;
    }

    cout << "UDP server is listening on port " << port << endl;
    cout << "Waiting for the first client message..." << endl;

    char firstMessage[1024];
    sockaddr_in clientAddress{};
    socklen_t clientLength = sizeof(clientAddress);

    ssize_t recvResult = recvfrom(serverSocket, firstMessage,
                                  sizeof(firstMessage) - 1, 0,
                                  (sockaddr *)&clientAddress,
                                  &clientLength);
    if (recvResult < 0)
    {
        cout << "Failed to receive message: " << strerror(errno) << endl;
        close(serverSocket);
        return 1;
    }

    firstMessage[recvResult] = '\0';
    cout << "Client: " << firstMessage << endl;

    if (strcmp(firstMessage, "exit") == 0)
    {
        close(serverSocket);
        return 0;
    }

    timeval timeout{};
    timeout.tv_sec = 1;
    timeout.tv_usec = 0;
    setsockopt(serverSocket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    thread t1(sendMessageThread, ref(running), serverSocket,
              clientAddress, clientLength);
    thread t2(receiveMessageThread, ref(running), serverSocket);

    t1.join();
    t2.join();

    close(serverSocket);
    return 0;
}
