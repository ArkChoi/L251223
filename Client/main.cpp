#define _WINSOCK_DEPRECATED_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS

#include <winsock2.h> //최상단에 있어야 한다고 한다.
#include <iostream>
#include <process.h>
#include <Windows.h>

unsigned RecvThread(void* Arg)
{
	SOCKET ServerSocket = *(SOCKET*)Arg;
	char Buffer[1024] = { 0, };
	while (true)
	{
		std::cout << "Chat : ";
		std::cin.getline(Buffer, sizeof(Buffer)); //blocking, Synchrous IO

		int SendBytes = send(ServerSocket, Buffer, (int)strlen(Buffer) + 1, 0); //아래도 같지만 ServerSocket 를 동시에 사용하나 읽기만 진행하니 동기화 안해도 된다고 한다.
	}
}

unsigned SendThread(void* Arg)
{
	SOCKET ServerSocket = *(SOCKET*)Arg;
	char Buffer[1024] = {0,};
	while (true)
	{
		//blocking, Synchronous IO
		int RecvBytes = recv(ServerSocket, Buffer, sizeof(Buffer), 0);

		std::cout << Buffer << std::endl;
	}
}

#pragma comment(lib, "ws2_32")

int main()
{
	WSAData wsaData;

	WSAStartup(MAKEWORD(2, 2), &wsaData);

	SOCKET ServerSocket = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
	SOCKADDR_IN ServerSockAddr;
	memset(&ServerSockAddr, 0, sizeof(ServerSockAddr));
	ServerSockAddr.sin_family = AF_INET;
	ServerSockAddr.sin_addr.s_addr = inet_addr("127.0.0.1");
	ServerSockAddr.sin_port = htons(33333);

	int Result = connect(ServerSocket, (SOCKADDR*)&ServerSockAddr, sizeof(ServerSockAddr));


	HANDLE Threads[2];

	Threads[0] = (HANDLE)_beginthreadex(0, 0, RecvThread, &ServerSocket, 0, 0);
	Threads[1] = (HANDLE)_beginthreadex(0, 0, SendThread, &ServerSocket, 0, 0);

	//while (true)
	//{
	//	Sleep(0); //Thread 를 양보해라 라는 의미라고 한다 (과거에 쓰던 방식) | 만일 안하면 CPU를 의미없이 점유한다고
	//}

	//singnaled 상태 대기, 즉 스레드 안끝나면 무한 대기
	DWORD ThreadResult = WaitForMultipleObjects(2, Threads, true, INFINITE);

	CloseHandle(Threads[0]);
	CloseHandle(Threads[1]);

	closesocket(ServerSocket);

	WSACleanup();

	return 0;
}