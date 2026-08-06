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

void sendMessageThread(atomic<bool>& running, int clientSocket, sockaddr_in serverAddress)
{
    while (running)
    {
        char ch[1024];
        cout << "Send to the server: " << flush;
        cin.getline(ch, sizeof(ch));

        if (!cin)
        {
            running = false;
            break;
        }

        ssize_t sendResult = sendto(clientSocket, ch, strlen(ch), 0,
                                    (sockaddr *)&serverAddress,
                                    sizeof(serverAddress));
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

void receiveMessageThread(atomic<bool>& running, int clientSocket)
{
    while (running)
    {
        char ch[1024];
        ssize_t recvResult = recvfrom(clientSocket, ch, sizeof(ch) - 1, 0,
                                      nullptr, nullptr);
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
        cout << "\nServer: " << ch << endl;

        if (strcmp(ch, "exit") == 0)
        {
            cout << "Server ended the connection." << endl;
            running = false;
            break;
        }
    }
}

int main()
{
    int clientSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (clientSocket < 0)
    {
        cout << "Failed to create socket." << endl;
        return 1;
    }

    int port = 8080;
    const char *ip = "127.0.0.1";

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(port);

    if (inet_pton(AF_INET, ip, &serverAddress.sin_addr) <= 0)
    {
        cout << "Invalid server address." << endl;
        close(clientSocket);
        return 1;
    }

    timeval timeout{};
    timeout.tv_sec = 1;
    timeout.tv_usec = 0;
    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    thread t1(sendMessageThread, ref(running), clientSocket, serverAddress);
    thread t2(receiveMessageThread, ref(running), clientSocket);

    t1.join();
    t2.join();

    close(clientSocket);
    return 0;
}
