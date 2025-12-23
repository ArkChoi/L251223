#define _WINSOCK_DEPRECATED_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS

#include <WinSock2.h>
#include <iostream>
#include <map>
#include <Windows.h>
#include <process.h>

#pragma comment(lib, "ws2_32")

CRITICAL_SECTION PlayerListCS;

std::map<SOCKET, SOCKADDR_IN> PlayerList;

std::string PrintAddress(SOCKET InSocket);

unsigned WorkerThread(void* Arg)
{
	SOCKET ClientSocket = *(SOCKET*)Arg;

	while (true)
	{
		//자료 요청
		char Buffer[1024] = { 0, };
		int RecvBytes = recv(ClientSocket, Buffer, sizeof(Buffer), 0); //blocking 함수 있는 부분에 임계구역을 주면 권한 있는 사용자가 메시지를 보내기 전까지 모두 blocking 당한다고..

		std::cout << "Client Massege : " << Buffer << std::endl;

		if (RecvBytes == 0)
		{
			std::cout << "Client disconnect : " << PrintAddress(ClientSocket) << std::endl;
			closesocket(ClientSocket);
			EnterCriticalSection(&PlayerListCS);
			PlayerList.erase(ClientSocket);
			LeaveCriticalSection(&PlayerListCS);
			break;
		}

		else if (RecvBytes < 0)
		{
			std::cout << "Client error disconnect : " << PrintAddress(ClientSocket) << std::endl;
			closesocket(ClientSocket);
			EnterCriticalSection(&PlayerListCS);
			PlayerList.erase(ClientSocket);
			LeaveCriticalSection(&PlayerListCS);
			break;
		}

		//std::cout << "Client send : " << Buffer << std::endl;

		EnterCriticalSection(&PlayerListCS); 
		//서버가 전체에게 다보냄
		for (const auto& Pair : PlayerList) //const auto& <- 문법적으로 더 빠른 탐색이라고 , 나중에 정리 ㄱㄱ
		{
			int SendBytes = send(Pair.first, Buffer, RecvBytes, 0); //없으면 탐색도중 이터레이터가 깨져서 Bad Case 기준 꺼질 수 있다고 한다.
		}
		LeaveCriticalSection(&PlayerListCS);
	}

	return 0;
}

std::string PrintAddress(SOCKET InSocket)
{
	SOCKADDR_IN GetSocketAddr;
	memset(&GetSocketAddr, 0, sizeof(GetSocketAddr));
	int GetSocketAddrLength = sizeof(GetSocketAddr);

	getpeername(InSocket, (SOCKADDR*)&GetSocketAddr, &GetSocketAddrLength);

	char Buffer[1024];
	sprintf(Buffer, "%s:%d", inet_ntoa(GetSocketAddr.sin_addr), ntohs(GetSocketAddr.sin_port));

	return Buffer;
}

int main()
{
	InitializeCriticalSection(&PlayerListCS);

	WSAData wsaData;
	int Result = WSAStartup(MAKEWORD(2, 2), &wsaData);
	if (Result < 0)
	{
		std::cout << "Error : " << GetLastError() << std::endl;
		exit(-1);
	}
	SOCKET ListenSocket = socket(PF_INET, SOCK_STREAM, 0);

	SOCKADDR_IN ListenSocketAddr;
	if (ListenSocket == INVALID_SOCKET)
	{
		std::cout << "socket Error : " << GetLastError() << std::endl;
		exit(-1);
	}

	memset(&ListenSocketAddr, 0, sizeof(ListenSocketAddr));
	ListenSocketAddr.sin_family = AF_INET;
	ListenSocketAddr.sin_addr.s_addr = inet_addr("127.0.0.1");
	ListenSocketAddr.sin_port = htons(33333);

	Result = bind(ListenSocket, (SOCKADDR*)&ListenSocketAddr, sizeof(ListenSocketAddr));
	if (Result == SOCKET_ERROR)
	{
		std::cout << "bind Error : " << GetLastError() << std::endl;
		exit(-1);
	}

	listen(ListenSocket, 5);

	std::cout << "StartServer" << std::endl;

	while (true)
	{
		//연결 요청
		SOCKADDR_IN ClientSockAddr;
		memset(&ClientSockAddr, 0, sizeof(ClientSockAddr));
		int ClientSockAddrLength = sizeof(ClientSockAddr);

		SOCKET ClientSocket = accept(ListenSocket, (SOCKADDR*)&ClientSockAddr, &ClientSockAddrLength);

		std::cout << "Client connect : " << PrintAddress(ClientSocket) << std::endl;
		EnterCriticalSection(&PlayerListCS);
		PlayerList[ClientSocket] = ClientSockAddr;
		LeaveCriticalSection(&PlayerListCS);

		//Client 1명당 1개의 Thread
		HANDLE ThreadHandle = (HANDLE)_beginthreadex(0,0,WorkerThread, &ClientSocket, 0,0);
		//본래는 스레드 핸들도 관리해야 하나 우린 패스
	}

	closesocket(ListenSocket);

	WSACleanup();

	DeleteCriticalSection(&PlayerListCS);

	return 0;
}