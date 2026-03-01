#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <conio.h>
#include <thread>

using namespace std;

#pragma comment(lib, "Ws2_32.lib")

#define DEFAULT_BUFLEN 4096


void receiveThread(SOCKET client)
{
	char nameBuffer[4096];
	while (true)
	{
		memset(nameBuffer, 0, 4096);
		int recvNameBuffer = recv(client, nameBuffer, sizeof(nameBuffer), 0);
		if (recvNameBuffer > 0)
		{
			cout << "\r" << string(nameBuffer, recvNameBuffer) << "\n> " << flush;
		}
		else if (recvNameBuffer <= 0)
		{
			cout << "Client disconnected from the server.\n";
			break;
		}
	}
}

int main()
{
	char szIPAddresses[20];
	cout << "Enter server IP address: ";
	cin >> szIPAddresses;
	cin.ignore();
	WSAData wsaClientData;
	int iResult;
	SOCKET connectSocket = INVALID_SOCKET;

	//Initialize winsock
	iResult = WSAStartup(MAKEWORD(2, 2), &wsaClientData);
	if (iResult != 0)
	{
		cout << "Start up failed. \n" << WSAGetLastError << endl;
		return 1;
	}

	//Create a socket for the client
	connectSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (connectSocket == SOCKET_ERROR)
	{
		cout << "Failed to create socket. \n" << WSAGetLastError() << endl;
		WSACleanup();
		return 1;
	}
	

	struct sockaddr_in clientSide;
	memset(&clientSide, 0, sizeof(clientSide));
	//Connect the client to the socket
	clientSide.sin_family = AF_INET;
	clientSide.sin_port = htons(5150);
	clientSide.sin_addr.s_addr = inet_addr(szIPAddresses);

	iResult = connect(connectSocket, (SOCKADDR*)&clientSide, sizeof(clientSide));
	if (iResult == SOCKET_ERROR)
	{
		cout << "Failed to connect the client to the server. \n" << WSAGetLastError() << endl;
		closesocket(connectSocket);
		WSACleanup();
		return 1;
	}
	//User have to indentify themself before they join the chatroom
	string username;
	cout << "Enter your username: ";
	getline(cin, username);
	send(connectSocket, (username + "\n").c_str(), username.length(), 0);
	//Receiving message from other clients	
	thread recvWork(receiveThread, connectSocket);
	recvWork.detach();
	string msg;
	while (true)
	{ 	
		//Send message to the server so the server sends to other client 
		cout << "> ";
		getline(cin, msg);	
		msg += "\n";
		send(connectSocket, msg.c_str(), msg.length(), 0);
	}
	//Disconnect the client from the server
	iResult = shutdown(connectSocket, SD_SEND);
	if (iResult == SOCKET_ERROR)
	{
		cout << "Shut down failed. \n" << WSAGetLastError() << endl;
		closesocket(connectSocket);
		WSACleanup();
		return 1;
	}
	cout << "Shut down completed.\n";
	//Clean up 
	closesocket(connectSocket);
	WSACleanup();

	return 0;
}