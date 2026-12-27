

#include <iostream>
#include <thread>
#include <queue>
#include <vector>
#include <mutex>
#include <condition_variable>

// 参数配置：3 生产者 + 3 消费者，各自生产 100,000 条
constexpr int ThreadNum = 3;
constexpr int CycleNum = 100000;

class BoundedBuffer {
private:
    size_t capacity_ = 10;
    std::queue<int> buffer_;
    std::condition_variable cv_not_full_;
    std::condition_variable cv_not_empty_;
    std::mutex mtx_;

public:
    BoundedBuffer() = default;
    explicit BoundedBuffer(size_t cap) : capacity_(cap) {}

    void push(int item) {
        std::unique_lock<std::mutex> lock(mtx_);
        cv_not_full_.wait(lock, [this]() { return buffer_.size() < capacity_; });
        buffer_.push(item);
        lock.unlock();
        cv_not_empty_.notify_one();
    }

    int pop() {
        std::unique_lock<std::mutex> lock(mtx_);
        cv_not_empty_.wait(lock, [this]() { return !buffer_.empty(); });
        int tem = buffer_.front();
        buffer_.pop();
        lock.unlock();
        cv_not_full_.notify_one();
        return tem;
    }
};

BoundedBuffer SharedBuffer(10);

int main() {
    std::vector<long long> counts(ThreadNum, 0);
    std::vector<long long> sums(ThreadNum, 0);

    std::vector<std::thread> producers;
    std::vector<std::thread> consumers;

    // 1. 同时拉起消费者与生产者线程，进入真并发
    for (int i = 0; i < ThreadNum; ++i) {
        consumers.emplace_back([&counts, &sums](int id) {
            while (true) {
                int tem = SharedBuffer.pop();
                if (tem == -1) {
                    break; // 收到毒丸，安全退出
                }
                counts[id]++;
                sums[id] += tem;
            }
        }, i);
    }

    for (int i = 0; i < ThreadNum; ++i) {
        producers.emplace_back([]() {
            for (int j = 1; j <= CycleNum; ++j) {
                SharedBuffer.push(j);
            }
        });
    }

    // 2. 等待所有生产者彻底收工
    for (auto& t : producers) {
        if (t.joinable()) {
            t.join();
        }
    }

    // 3. 主线程投下与消费者数量相等的毒丸
    for (int i = 0; i < ThreadNum; ++i) {
        SharedBuffer.push(-1);
    }

    // 4. 等待所有消费者安全退出
    for (auto& t : consumers) {
        if (t.joinable()) {
            t.join();
        }
    }

    // 5. 汇总核对守恒
    long long total_count = 0;
    long long total_sum = 0;
    for (int i = 0; i < ThreadNum; ++i) {
        total_count += counts[i];
        total_sum += sums[i];
    }

    long long expected_count = static_cast<long long>(ThreadNum) * CycleNum;
    long long expected_sum = static_cast<long long>(ThreadNum) * CycleNum * (CycleNum + 1) / 2;

    std::cout << "总消费条数：" << total_count << "（理论值：" << expected_count << "）\n";
    std::cout << "总消费数值：" << total_sum << "（理论值：" << expected_sum << "）\n";

    return 0;
}
