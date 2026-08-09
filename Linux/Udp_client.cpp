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
void sendMessageThread(int clientSocket, sockaddr_in serverAddress)
{
    while (running)
    {
        char ch[1024];
        {
            lock_guard<mutex> lock(m);
            ShowPrompt();
        }
        cin.getline(ch, sizeof(ch));

        ssize_t sendResult = sendto(clientSocket, ch, strlen(ch), 0,
                                    (sockaddr *)&serverAddress,
                                    sizeof(serverAddress));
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

void receiveMessageThread(int clientSocket)
{
    while (running)
    {
        char ch[1024];
        ssize_t recvResult = recvfrom(clientSocket, ch, sizeof(ch) - 1, 0,
                                      nullptr, nullptr);
        if(recvResult>0)
        {        
            ch[recvResult] = '\0';
            if (strcmp(ch, "exit") == 0)
            {
                lock_guard<mutex> lock(m);
                cout << "\nServer ended the connection ❌" << endl;
                running = false;
                break;
            }
            else
            {
                
                lock_guard<mutex> lock(m);                
                cout << "\n➡️ Got from Server: " << ch << endl;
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

    thread t1(sendMessageThread, clientSocket, serverAddress);
    thread t2(receiveMessageThread, clientSocket);

    t1.join();
    t2.join();

    close(clientSocket);
    return 0;
}
