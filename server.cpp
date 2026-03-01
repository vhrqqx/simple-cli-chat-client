#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <map>

using namespace std;
#define DEFAULT_BUFFER_SIZE 1024
#pragma comment(lib, "Ws2_32.lib")

map<SOCKET, string> clientUserName;


void broadcast_message(const string& message, SOCKET sender, fd_set& master)
{
	for (int i = 0; i < (int)master.fd_count; i++)
	{
		SOCKET outSock = master.fd_array[i];
		if (outSock != sender)
		{
			send(outSock, message.c_str(), message.size(), 0);
		}
	}
}

int main()
{
	WSADATA wsaData;
	char recvbuffer[4096];
	int recvbuflen = 4096;
	int iResult, iSendResult;
	SOCKET listenSocket = INVALID_SOCKET;
	//Initialize winsock
	iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
	if (iResult != 0)
	{
		cout << "Start up failed. \n" << WSAGetLastError() << endl;
		return 1;
	}

	//Create a listening socket for the server
	listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (listenSocket == SOCKET_ERROR)
	{
		cout << "Failed to create a socket. \n" << WSAGetLastError() << endl;
		WSACleanup();
		return 1;
	}

	cout << "Socket created. \n";

	struct sockaddr_in hostServer;
	struct sockaddr_in clientSock;
	memset(&hostServer, 0, sizeof(hostServer));
	//set up sockaddr_in structure
	hostServer.sin_family = AF_INET;
	hostServer.sin_port = htons(5150);
	hostServer.sin_addr.s_addr = inet_addr("127.0.0.1");

	//Binding a socket to an IP address and port
	iResult = bind(listenSocket, (SOCKADDR*)&hostServer, sizeof(hostServer));
	if (iResult == SOCKET_ERROR)
	{
		cout << "Binding failed. \n" << WSAGetLastError() << endl;
		closesocket(listenSocket);
		WSACleanup();
		return 1;
	}
	cout << "Binding successful.\n";

	//Listen for a client connection
	cout << "Listening to the connection....\n";
	if (listen(listenSocket, SOMAXCONN) == SOCKET_ERROR)
	{
		cout << "Failed to listen to a requested connection. \n" << WSAGetLastError() << endl;
		closesocket(listenSocket);
		WSACleanup();
		return 1;
	}



	//initialize fd_set for multiple connection
	fd_set master;
	FD_ZERO(&master);
	FD_SET(listenSocket, &master);
	memset(&clientSock, 0, sizeof(clientSock));
	int addr_len = sizeof(clientSock);
	while (true)
	{
		fd_set copy = master;
		int socketCount = select(0, &copy, nullptr, nullptr, nullptr);
		for (int i = 0; i < socketCount; i++)
		{
			SOCKET sock = copy.fd_array[i];
			if (sock == listenSocket)
			{
				//Accept new connection
				SOCKET client = accept(listenSocket, (SOCKADDR*)&clientSock, &addr_len);
				if (client == INVALID_SOCKET) continue;
				//receive client's username
				char nameBuffer[1024];
				memset(nameBuffer, 0, 1024);
				int nameRecv = recv(client, nameBuffer, sizeof(nameBuffer), 0);
				if (nameRecv <= 0)
				{
					closesocket(client);
					continue;
				}
				string username(nameBuffer, nameRecv);
				if (!username.empty() && username.back() == '\n')
				{
					username.pop_back();
				}
				//Store username in mapped socket
				clientUserName[client] = username;
				//Add new connection to list of connected client
				FD_SET(client, &master);
				//Send a welcome message
				string wlcMsg = "Welcome to the server!\n";
				cout << "New client connected to the server!\n";
				send(client, wlcMsg.c_str(), wlcMsg.size() + 1, 0);
				string joinMsg = username + " has joined the chatroom with us!\n";
				cout << joinMsg << "\n";
				broadcast_message(joinMsg, client, master);
			}
			else
			//Clients sending message to each other
			{
				char buffer[4096];
				memset(buffer, 0, 4096);

				//Receive message from other clients
				int bytesReceived = recv(sock, buffer, 4096, 0);
				if (bytesReceived <= 0)
				{
					string username = clientUserName[sock];
					string leaveMsg = username + " has left the chatroom.\n";
					cout << leaveMsg << endl;
					broadcast_message(leaveMsg, sock, master);
					clientUserName.erase(sock);
					closesocket(sock);
					FD_CLR(sock, &master);
				}
				//send message to other clients
				else 
				{
					string username = clientUserName[sock];
					string usrmsg = username + ": " + string(buffer, bytesReceived);
					cout << usrmsg << endl;
					broadcast_message(usrmsg, sock, master);
				}
			}
		}
	}

	//Clean up 
	closesocket(listenSocket);
	WSACleanup();
	return 0;
}