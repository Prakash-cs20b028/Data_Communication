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
#include <mutex>

using namespace std;

atomic<bool> running(true);
mutex m;

void ShowPrompt()
{
    cout << "Send to the server✅: " << flush;
}
void sendMessageThread(int serverSocket,
                       sockaddr_in clientAddress, socklen_t clientLength)
{
    while (running)
    {
        char ch[1024];
        {
            lock_guard<mutex> lock(m);
            ShowPrompt();
        }
        cin.getline(ch, sizeof(ch));

        ssize_t sendResult = sendto(serverSocket, ch, strlen(ch), 0,
                                    (sockaddr *)&clientAddress,
                                    clientLength);
        if (sendResult < 0)
        {
            lock_guard<mutex> lock(m);  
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

void receiveMessageThread(int serverSocket)
{
    while (running)
    {
        char ch[1024];
        sockaddr_in clientAddress{};
        socklen_t clientLength = sizeof(clientAddress);

        ssize_t recvResult = recvfrom(serverSocket, ch, sizeof(ch) - 1, 0,
                                      (sockaddr *)&clientAddress,
                                      &clientLength);
        if(recvResult>0)
        {        
            ch[recvResult] = '\0';
            if (strcmp(ch, "exit") == 0)
            {
                lock_guard<mutex> lock(m);
                cout << "Server ended the connection:❌" << endl;
                running = false;
                break;
            }
            else
            {
                
                lock_guard<mutex> lock(m);                
                cout << "\n➡️ Got from Client: " << ch << endl;
                ShowPrompt();
            }
        }
        else if (recvResult == 0)
        {
            lock_guard<mutex> lock(m);
            cout << "\nServer closed the connection:❌" << endl;
            running = false;
            break;
        }
        else
        {            
            lock_guard<mutex> lock(m);
            cout << "Failed to receive message: " << strerror(errno) << endl;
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
    cout << "\n➡️ Got from Client: " << firstMessage << endl;

    if (strcmp(firstMessage, "exit") == 0)
    {
        close(serverSocket);
        return 0;
    }
    
    thread t1(sendMessageThread, serverSocket, clientAddress, clientLength);
    thread t2(receiveMessageThread, serverSocket);

    t1.join();
    t2.join();

    close(serverSocket);
    return 0;
}
