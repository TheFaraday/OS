#include<iostream>
#include<vector>
#include<chrono>
#include<iomanip>
//parameter setting
constexpr int SizeNum = 8192;
//parameter setting
using namespace std;
int main()
{
 vector<int> Data(SizeNum*SizeNum,1);
 long long sum_row = 0;
 long long sum_col =0;
 //行相加看时间是多少
 auto t1 = chrono::steady_clock::now();
 for(int i = 0;i<SizeNum;i++)
 {
	 for(int j = 0;j<SizeNum;j++)
	 {
		 sum_row+=Data[i*SizeNum+j];
	 
	 }
 }
 auto t2 = chrono::steady_clock::now();
 double row_ms = std::chrono::duration<double, std::milli>(t2 - t1).count();
 //列相加看时间是多少
 auto t3 = chrono::steady_clock::now();
 for(int i = 0;i<SizeNum;i++)
 {
	 for(int j = 0;j<SizeNum;j++)
	 {
		 sum_col+=Data[j*SizeNum+i];
	 
	 }
 }
 auto t4 = chrono::steady_clock::now();
 double col_ms = std::chrono::duration<double, std::milli>(t4 - t3).count();
std::cout << std::fixed << std::setprecision(2);
    std::cout << "按行遍历耗时: " << row_ms << " ms | 校验和: " << sum_row << "\n";
    std::cout << "按列遍历耗时: " << col_ms << " ms | 校验和: " << sum_col << "\n";
    std::cout << "速度倍率 (列/行): " << (col_ms / row_ms) << "x\n";

}
