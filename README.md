Operating Systems Experiments (C++17 / Linux)

基于 Linux (WSL) 与 C++17 编写的操作系统核心机制实证实验集，涵盖**多线程并发同步与死锁分析**、**CPU 缓存空间局部性压测**以及**虚拟内存页面置换仿真与 Belady 异常验证**。

## 目录结构

| 文件名 | 所属实验 | 内容说明 |
| :--- | :--- | :--- |
| `thread.cpp` | 实验一 | 多线程锁竞争压测（互斥锁 / 自旋锁对比） |
| `boundbuffer.cpp` | 实验一 | 生产者-消费者有界缓冲区管程实现 |
| `philosopher.cpp` | 实验一 | 哲学家就餐问题：死锁复现与两种破除策略（资源全序 / `std::scoped_lock`） |
| `locality.cpp` | 实验二 | `8192 × 8192` 二维矩阵行主序与列主序遍历缓存局部性基准测试 |
| `page_replace.cpp` | 实验三 | OPT、`O(1)` LRU、Clock、FIFO 页面置换仿真及 Belady 异常抓包 |
| `results.csv` | 实验三 | 80/20 局部性万级访存序列在页框数 4–20 下的缺页率实测数据 |
| `plot_results.py` | 实验三 | 基于 `matplotlib` 的双子图可视化脚本 |
| `figure_8_17_report.png` | 实验三 | 四算法缺页率曲线（复刻教材 Figure 8.17）与 Belady 异常对比图 |

## 运行环境

- **OS**: Linux / WSL2
- **Compiler**: `g++` (支持 C++17，编译参数 `-std=c++17 -O2 -pthread`)
- **Visualization**: Python 3 + `matplotlib`
这些文件是本人在操作系统课程实现中，在ai的教学之下一步步手写出来的代码。以下是对实验的一些说明：
1.实验1上半部分，thread.cpp 通过c++的thread语法和mutex语法创建了基本的多线程竞争环境，并将自己手写的自旋锁于c++自带的自旋锁进行比对，得出结论：c++自旋锁的速度是我的5倍以上。
2.boundbuffer.cpp,在实验1的基础上进一步深入了操作系统中的同步机制，了解并调用了c++自带的compareandswap原语，成功实现了生产者和消费者的模型,并以投毒的形式实现了消费者的退场
3.实验二，8192的大型矩阵验证了缓存命中的局部性，得出行主序和列主序的访问速度在C++-02的运行环境是六到七倍的速度倍率差
4.实验二下半部分。通过冷热半区随机生成trace数组模拟四算法缺页率曲线，并手动实现了belady异常，直观感受到了opt算法作为“最低下限”的直观含义

这些文件仅为本人在期末复习阶段随手写下的操作系统“课后作业性质”的算法模拟，仅供参考
---

## 实验一：并发同步、死锁复现与内核态验证

### 编译与运行

```bash
g++ -std=c++17 -O2 -pthread thread.cpp -o bench && ./bench
g++ -std=c++17 -O2 -pthread boundbuffer.cpp -o ex1_buffer && ./ex1_buffer
g++ -std=c++17 -O2 -pthread philosopher.cpp -o ex1_philosophers && ./ex1_philosophers

###


