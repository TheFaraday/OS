#include<iostream>
#include<array>
#include<thread>
#include<mutex>
#include<vector>
#include<chrono>
#include<string>
#include<algorithm>
//parameter
constexpr int MealNum = 20;
constexpr int ForkNum = 5;
//parameter
using namespace std;
mutex printmtx;
array<mutex,ForkNum> Fork;
void safe_print(const string& msg)
{
unique_lock<mutex> printlock(printmtx);
cout<<msg<<"\n";
}

void philosopher(int id,int mode)
{
	int left = id;
	int right = (id+1)%ForkNum;
	int first = min(left,right);
	int second = max(left,right);

 for(int i =0;i<MealNum;i++)
 {
   if(mode==1)//普通死锁复现
   {
	   unique_lock<mutex> mealleftlock(Fork[left]);
	   safe_print(to_string(id) + "号哲学家拿起了左手筷子 " + to_string(left));
	   this_thread::sleep_for(std::chrono::milliseconds(100));
	   unique_lock<mutex> mealrightlock(Fork[right]);
	   safe_print(to_string(id) + "号哲学家拿起了右手筷子 " + to_string(right));
	   safe_print(to_string(id)+"号哲学家第"+to_string(i+1)+"次就餐完成");

   }
   else if(mode==2)//破坏循环条件
   { 
   unique_lock<mutex> mealleftlock(Fork[second]);
	   this_thread::sleep_for(std::chrono::milliseconds(100));
	   unique_lock<mutex> mealrightlock(Fork[first]);
	   safe_print(to_string(id)+"号哲学家第"+to_string(i+1)+"次就餐完成");

   }
   else if(mode==3)//破坏占有且等待
   {
	   scoped_lock<mutex,mutex> lock(Fork[left],Fork[right]);
	   this_thread::sleep_for(std::chrono::milliseconds(100));
           safe_print(to_string(id)+"号哲学家第"+to_string(i+1)+"次就餐完成");
   }
 
  }





  }
int main()
{
	int Mode = 0;
	cout<<"请输入要测试的模式：";
	cin>>Mode;
	vector<thread> Threads;
	for(int i = 0;i<ForkNum;i++)
	{
		Threads.emplace_back(philosopher,i,Mode);
	}
	for(auto& t: Threads)
	{
		if(t.joinable())
		{
			t.join();
		}
	}
	return 0;


}
