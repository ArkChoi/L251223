//어제 한 것 : window api thread, os mative thread
//이번에 하는 것 : STL c++ 11 표준, thread

#include <thread>
#include <iostream>
#include <mutex> //상호 배재를 위해 사용 | 상호 배재 < 임계 구역

int Number = 0;

std::mutex NumberMutex;

void IncresementThread()
{
	for (int i=0; i < 1000000; ++i)
	{
		NumberMutex.lock(); //크리티컬 섹션과 같은 역활, 여기서는 락 건다고 한다.
		Number++;
		NumberMutex.unlock();
	}
}
void DecresementThread()
{
	for (int i = 0; i < 1000000; ++i)
	{
		NumberMutex.lock();
		Number--;
		NumberMutex.unlock();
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