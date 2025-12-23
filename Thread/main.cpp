//어제 한 것 : window api thread, os mative thread
//이번에 하는 것 : STL c++ 11 표준, thread

#include <Windows.h>
#include <thread>
#include <iostream>
#include <mutex> //상호 배재를 위해 사용 | 상호 배재 < 임계 구역

int Number = 0;

std::mutex NumberMutex; //선언

volatile long spinLock = 0; //volatile <- 컴파일러 자동 최적화를 막는 키워드라고 한다. | 스레드 사용 전에는 의미가 없다.

//atomic 작업 | OS단에서 건들거나, STL atomic 변수 쓰거나..
//직접 spinLock 기법으로 구현하기
//void Lock(volatile long* InLock)
//{
//	while (InterlockedCompareExchange(InLock, 1, 0) != 0) //비교 후 내가 원하는 값이면 넣어주고 아니면 리턴
//	{
//
//	}
//}

//void UnLock(volatile long* InLock)
//{
//	InterlockedExchange(InLock, 0);
//}

class SpinLock2
{
public:
	SpinLock2()
	{

	}

	virtual ~SpinLock2()
	{

	}

	void lock()
	{
		//CAS 명령어(Compare and Swap) | 이걸 사용하는 것이라고 한다. <- 성능이 제일 빠르다는 것 같다만..
		while (InterlockedCompareExchange(&LockCount, 1, 0) != 0) //비교 후 내가 원하는 값이면 넣어주고 아니면 리턴
		{

		}
	}

	void UnLock()
	{
		InterlockedExchange(&LockCount, 0);
	}
protected:
	volatile long LockCount = 0;
};

SpinLock2 NumberLock;

void IncresementThread()
{
	for (int i=0; i < 1000000; ++i)
	{
		NumberLock.lock();
		//Lock(&spinLock);
		//std::lock_guard<std::mutex> lock(NumberMutex); //Scope(Block) 지나가면 자동으로 락이 풀리는 뮤텍스 락이라고 한다. 
		// 위 설명 이어간다. | 보통 실무에서 사용함 | 하드웨어가 지원하는 기능이라고 한다. (구형 CPU 경우 안될때도 가끔 있음) | 구조는 스핀락이라고 한다.
		//NumberMutex.lock(); //크리티컬 섹션과 같은 역활, 여기서는 락 건다고 한다.
		Number++; //임계구역은 Load만 한다면 상관이 없다, 쓰는게 들어가는 순간 꼭 필요하다는 것이다.
		//NumberMutex.unlock();
		//UnLock(&spinLock);
		NumberLock.UnLock();
	}
}
void DecresementThread()
{
	for (int i = 0; i < 1000000; ++i)
	{
		NumberLock.lock();
		//Lock(&spinLock);
		//std::lock_guard<std::mutex> lock(NumberMutex);
		//NumberMutex.lock();
		Number--;
		//NumberMutex.unlock();
		//UnLock(&spinLock);
		NumberLock.UnLock();
	}
}

int main()
{
	std::thread Incresement(IncresementThread); //OS 별 상관성 없이 thread를 사용하기 위해 사용
	std::thread Decresement(DecresementThread);

	Incresement.join(); //스레드가 작업 끝날때 까지 대기 시키는 함수
	Decresement.join();
	//Incresement.detach(); //부모와 자식 스레드간의 연결성을 끊어내는 함수

	//즉 정리하자면 STL 표준은 좀더 추상화 해서 사용하기 편리하게 만들어 준 라이브러리다.

	std::cout << Number << std::endl;

	return 0;
}

//나중에 확장은 std::atomic - SpinLock 구현 및 설명 하라고..