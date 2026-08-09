#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <cstring>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

using namespace std;

atomic<bool> running(true);
mutex m;

void showPrompt()
{
    cout << "Send to the server✅: " << flush;
}

void sendMessageThread(int clientSocket)
{
    while (running)
    {
        string input;
        {
            lock_guard<mutex> lock(m);
            showPrompt();
        }

        if (!getline(cin, input))
        {
            running = false;
            break;
        }

        int sendResult = send(clientSocket, input.c_str(), input.length(), 0);
        if (sendResult < 0)
        {
            lock_guard<mutex> lock(m);
            cout << "Failed to send message: ❌" << endl;
            running = false;
            break;
        }

        if (input == "exit")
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
        char buffer[1024];
        int recvResult = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

        if (recvResult > 0)
        {
            buffer[recvResult] = '\0';
            if(strcmp(buffer, "exit") == 0)
            {
                lock_guard<mutex> lock(m);
                cout << "\nServer ended the connection: ❌" << endl;
                running = false;
                break;
            }
            else
            {
                lock_guard<mutex> lock(m);
                cout << "\n➡️ Got from Server: " << buffer << endl;
                showPrompt();
            }
        }
        else if (recvResult == 0 or recvResult < 0)
        {
            lock_guard<mutex> lock(m);
            cout << "\nServer closed the connection:❌" << endl;
            running = false;
            break;
        }
        
    }
}

int main()
{
    int clientSocket = socket(AF_INET, SOCK_STREAM, 0); // af_inet-> ipv4 or ipv6, sock_stream-> tcp, 0-> default protocol
    if (clientSocket < 0)
    {
        cout << "Failed to create socket." << endl;
        return 1;
    }
    int port = 8080;
    const char *ip = "127.0.0.1";

    // Prepares the address of the server.
    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(port);

    if (inet_pton(AF_INET, ip, &serverAddress.sin_addr) <= 0)
    {
        cout << "Invalid server address." << endl;
        close(clientSocket);
        return 1;
    }

    if (connect(clientSocket, (sockaddr*)&serverAddress, sizeof(serverAddress)) < 0)
    {
        cout << "Failed to connect to server." << endl;
        close(clientSocket);
        return 1;
    }

    cout << "Connected to server!" << endl;


    thread t1(sendMessageThread, clientSocket);
    thread t2(receiveMessageThread, clientSocket);

    if (t1.joinable())
        t1.join();

    running = false;

    shutdown(clientSocket, SHUT_RDWR);

    if (t2.joinable())
        t2.join();

    close(clientSocket);

    return 0;
}
