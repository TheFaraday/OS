#include<vector>
#include<iostream>
#include<atomic>
#include<mutex>
#include<chrono>
#include<functional>
#include<thread>

//parameter setting

int ThreadNum =4;

int CycleNum = 10000000;

std::mutex mtx;


//parameter setting
using namespace std;
class SpinLock
{
private:
	atomic<bool> flag = false;
public:
        void lock()
	{
		bool expected = false;
		while (!flag.compare_exchange_weak(expected, true, memory_order_acquire))
		{expected = false;
		}
	}
			void unlock()
	{
		flag.store(false,memory_order_release);
	
	}



};

SpinLock spin;





void ThreadsCycle(long long& InSharedValue,function<void(long long&)> InTestFunc)
{
 vector<thread> threads;
 for(int i = 0;i<ThreadNum;i++)
 {
   threads.emplace_back(InTestFunc,ref(InSharedValue));
 
 }
 for(auto& t:threads)
 {
	 if(t.joinable())
	 {
		 t.join();
	 }
 
 
 }
}

void TestThreadWithNoLock(long long& InSharedVal)
{

for(int i = 0;i<CycleNum;i++)
{
asm volatile("" ::: "memory");
 InSharedVal++;
}

}

void TestThreadWithMutex(long long& InSharedVal)
{
for(int i =0;i<CycleNum;i++)
{
 lock_guard<mutex> spinlock(mtx);
 InSharedVal++;

}
}

void TestThreadWithSpinLock(long long& InSharedVal)
{
for(int i = 0;i<CycleNum;i++)
{
	lock_guard<SpinLock> spinlock(spin);
        InSharedVal++;
}
}

void Test(int InNum,function<void(long long&)>InTestFunc)
{
	cout<<"进行第"<<InNum<<"组测试"<<"\n";
        long long sharedval=0;
	auto start_time = chrono::steady_clock::now();
	ThreadsCycle(sharedval,InTestFunc);
	auto end_time = chrono::steady_clock::now();
	std::chrono::duration<double, std::milli> elapsed = end_time - start_time;
	cout<<"用时是："<<elapsed.count()<<"ms,计算结果是："<<sharedval<<"\n";

}
int main()
{
	Test(1,TestThreadWithNoLock);
	Test(2,TestThreadWithMutex);
	Test(3,TestThreadWithSpinLock);
	return 0;




}
