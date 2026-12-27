#include <iostream>
#include <vector>
#include <queue>
#include <list>
#include <climits>
#include <algorithm>
#include <unordered_set>
#include <unordered_map>
#include <random>
#include <fstream>
#include <iomanip>
#include <string>

constexpr int MaxFrameNum = 20;

using namespace std;

int simulate_fifo(const vector<int>& trace, int frames) {
    queue<int> qu;
    unordered_set<int> members;
    int faults = 0;

    for (int page : trace) {
        if (members.count(page)) {
            continue;
        }

        faults++;
        if ((int)members.size() == frames) {
            int victim = qu.front();
            qu.pop();
            members.erase(victim);
        }

        qu.push(page);
        members.insert(page);
    }
    return faults;
}

int simulate_clock(const vector<int>& trace, int frames) {
    vector<int> Frame(frames, -1);
    vector<int> RefBit(frames, 0);
    unordered_map<int, int> page_to_slot;
    int hand = 0;
    int faults = 0;

    for (int page : trace) {
        auto it = page_to_slot.find(page);
        if (it != page_to_slot.end()) {
            RefBit[it->second] = 1;
        } else {
            while (RefBit[hand] > 0) {
                RefBit[hand] = 0;
                hand = (hand + 1) % frames;
            }
            if (Frame[hand] != -1) {
                page_to_slot.erase(Frame[hand]);
            }
            Frame[hand] = page;
            RefBit[hand] = 1;
            page_to_slot[page] = hand;
            hand = (hand + 1) % frames;
            faults++;
        }
    }
    return faults;
}

int simulate_LRU(const vector<int>& trace, int frames) {
    unordered_map<int, list<int>::iterator> page_to_node;
    list<int> lru;
    int faults = 0;

    for (int page : trace) {
        auto it = page_to_node.find(page);
        if (it != page_to_node.end()) {
            lru.splice(lru.begin(), lru, it->second);
            continue;
        }

        faults++;
        if ((int)lru.size() == frames) {
            int victim = lru.back();
            lru.pop_back();
            page_to_node.erase(victim);
        }

        lru.push_front(page);
        page_to_node[page] = lru.begin();
    }
    return faults;
}

int simulate_opt(const vector<int>& trace, int F) {
    if (trace.empty() || F <= 0) return 0;

    int n = static_cast<int>(trace.size());
    int max_page = *max_element(trace.begin(), trace.end());

    vector<int> next_pos(n, INT_MAX);
    vector<int> last_seen(max_page + 1, INT_MAX);
    for (int i = n - 1; i >= 0; --i) {
        int p = trace[i];
        next_pos[i] = last_seen[p];
        last_seen[p] = i;
    }

    vector<int> frames;
    vector<int> next_use;
    frames.reserve(F);
    next_use.reserve(F);

    int faults = 0;
    for (int i = 0; i < n; ++i) {
        int page = trace[i];

        int hit_idx = -1;
        for (int k = 0; k < static_cast<int>(frames.size()); ++k) {
            if (frames[k] == page) {
                hit_idx = k;
                break;
            }
        }

        if (hit_idx != -1) {
            next_use[hit_idx] = next_pos[i];
            continue;
        }

        faults++;
        if (static_cast<int>(frames.size()) < F) {
            frames.push_back(page);
            next_use.push_back(next_pos[i]);
        } else {
            int victim = 0;
            for (int k = 1; k < F; ++k) {
                if (next_use[k] > next_use[victim]) {
                    victim = k;
                }
            }
            frames[victim] = page;
            next_use[victim] = next_pos[i];
        }
    }
    return faults;
}
// 生成带 80/20 局部性与工作集阶段切换的访存序列
// length: 总访存次数 | total_pages: 虚拟页总数 | phase_len: 每隔多少次切换热点区间
vector<int> generate_locality_trace(int length, int total_pages, int phase_len, unsigned int seed = 42) {
    mt19937 gen(seed); // 固定随机种子，确保每次复现与写报告的数据严格一致
    uniform_real_distribution<double> prob_dist(0.0, 1.0);

    int hot_count = total_pages / 5; // 20% 热点页（total_pages = 80 时为 16 页）
    uniform_int_distribution<int> hot_offset(0, hot_count - 1);
    uniform_int_distribution<int> cold_offset(hot_count, total_pages - 1);

    vector<int> trace;
    trace.reserve(length);

    for (int i = 0; i < length; ++i) {
        // 每跑完 phase_len 次，热点窗口整体平移一段（模拟程序切换代码段/数据段）
        int phase = i / phase_len;
        int hot_start = (phase * hot_count) % total_pages;

        // 80% 概率落在热点区间 [0, hot_count - 1]，20% 概率落在冷门区间 [hot_count, total_pages - 1]
        int offset = (prob_dist(gen) < 0.80) ? hot_offset(gen) : cold_offset(gen);
        trace.push_back((hot_start + offset) % total_pages);
    }
    return trace;
}
int main() {
    // ==================== 1. Belady 异常抓包验证 ====================
    vector<int> belady_trace = {1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5};
    cout << "===== 1. Belady 异常验证 (序列长度 = " << belady_trace.size() << ") =====\n";
    cout << left << setw(10) << "Frames"
         << setw(8) << "OPT"
         << setw(8) << "LRU"
         << setw(8) << "Clock"
         << setw(8) << "FIFO" << "\n";

    for (int f : {3, 4}) {
        cout << left << setw(10) << f
             << setw(8) << simulate_opt(belady_trace, f)
             << setw(8) << simulate_LRU(belady_trace, f)
             << setw(8) << simulate_clock(belady_trace, f)
             << setw(8) << simulate_fifo(belady_trace, f) << "\n";
    }
    cout << "\n";

    // ==================== 2. 80/20 局部性万级序列扫描 & 导出 CSV ====================
    constexpr int TraceLen   = 10000;
    constexpr int TotalPages = 80;
    constexpr int PhaseLen   = 2500; // 共 4 个工作集阶段

    vector<int> trace = generate_locality_trace(TraceLen, TotalPages, PhaseLen, 42);

    const string csv_file = "results.csv";
    ofstream out(csv_file);
    if (!out.is_open()) {
        cerr << "无法创建输出文件: " << csv_file << "\n";
        return 1;
    }

    out << "frames,OPT,LRU,Clock,FIFO\n";
    out << fixed << setprecision(4);

    cout << "===== 2. 80/20 局部性缺页率扫描 (总访存 = " << TraceLen << ") =====\n";
    cout << left << setw(8) << "Frames"
         << setw(10) << "OPT"
         << setw(10) << "LRU"
         << setw(10) << "Clock"
         << setw(10) << "FIFO" << "\n";
    cout << fixed << setprecision(4);

    double total = static_cast<double>(trace.size());
    for (int f = 4; f <= MaxFrameNum; ++f) {
        double opt_rate   = simulate_opt(trace, f)   / total;
        double lru_rate   = simulate_LRU(trace, f)   / total;
        double clock_rate = simulate_clock(trace, f) / total;
        double fifo_rate  = simulate_fifo(trace, f)  / total;

        // 写入 CSV 文件
        out << f << "," << opt_rate << "," << lru_rate << ","
            << clock_rate << "," << fifo_rate << "\n";

        // 终端同步打印一份便于当场核对
        cout << left << setw(8) << f
             << setw(10) << opt_rate
             << setw(10) << lru_rate
             << setw(10) << clock_rate
             << setw(10) << fifo_rate << "\n";
    }

    out.close();
    cout << "\n数据已导出至 " << csv_file << "\n";
    return 0;
}

