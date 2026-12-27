import csv
import matplotlib

# 使用无界面后端，避免 WSL 终端因缺少图形显示环境报错
matplotlib.use("Agg")
import matplotlib.pyplot as plt


def load_csv(filepath):
    frames, opt, lru, clock, fifo = [], [], [], [], []
    with open(filepath, "r", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            frames.append(int(row["frames"]))
            opt.append(float(row["OPT"]))
            lru.append(float(row["LRU"]))
            clock.append(float(row["Clock"]))
            fifo.append(float(row["FIFO"]))
    return frames, opt, lru, clock, fifo


def main():
    frames, opt, lru, clock, fifo = load_csv("results.csv")

    plt.rcParams["axes.unicode_minus"] = False
    fig, (ax1, ax2) = plt.subplots(
        1, 2, figsize=(13.5, 5.2), gridspec_kw={"width_ratios": [1.55, 1.0]}
    )

    # ==================== 左图：四算法缺页率曲线 (复刻 Figure 8.17) ====================
    ax1.plot(frames, fifo,  color="#D62728", marker="x", linewidth=2.0, markersize=6, label="FIFO")
    ax1.plot(frames, clock, color="#FF7F0E", marker="^", linewidth=2.0, markersize=5.5, label="Clock")
    ax1.plot(frames, lru,   color="#1F77B4", marker="s", linewidth=2.0, markersize=5, label="LRU (O(1))")
    ax1.plot(frames, opt,   color="#2CA02C", marker="o", linewidth=2.2, markersize=5, label="OPT (Lower Bound)")

    # 标注 20% 热点工作集大小 (16 页) 与冷门访存下限 (0.20)
    ax1.axvline(x=16, color="gray", linestyle="--", linewidth=1.1, alpha=0.75)
    ax1.text(16.25, 0.78, "Hot Working Set\n(16 Pages)", fontsize=9, color="#444444")

    ax1.axhline(y=0.20, color="#2CA02C", linestyle=":", linewidth=1.1, alpha=0.65)
    ax1.text(4.3, 0.215, "20% Cold-Access Floor", fontsize=8.5, color="#2CA02C")

    ax1.set_title("(a) Page Fault Rate vs. Frame Count (80/20 Locality, N=10,000)", fontsize=11.5, fontweight="bold")
    ax1.set_xlabel("Number of Physical Frames", fontsize=10.5)
    ax1.set_ylabel("Page Fault Rate", fontsize=10.5)
    ax1.set_xticks(frames)
    ax1.set_ylim(0.10, 0.90)
    ax1.grid(True, linestyle="--", alpha=0.45)
    ax1.legend(frameon=True, fontsize=9.5, loc="upper right")

    # ==================== 右图：Belady 异常实测对比柱状图 ====================
    algos = ["OPT", "LRU", "Clock", "FIFO"]
    faults_f3 = [7, 10, 9, 9]
    faults_f4 = [6, 8, 10, 10]

    x_pos = list(range(len(algos)))
    width = 0.34

    bars3 = ax2.bar(
        [x - width / 2 for x in x_pos], faults_f3, width,
        label="Frames = 3", color="#6BAED6", edgecolor="black", linewidth=0.7
    )
    bars4 = ax2.bar(
        [x + width / 2 for x in x_pos], faults_f4, width,
        label="Frames = 4", color="#FD8D3C", edgecolor="black", linewidth=0.7
    )

    # 柱顶数值标签
    for bars in (bars3, bars4):
        for bar in bars:
            h = bar.get_height()
            ax2.text(
                bar.get_x() + bar.get_width() / 2, h + 0.18, f"{int(h)}",
                ha="center", va="bottom", fontsize=9.5, fontweight="bold"
            )

    # 高亮标注 Clock 与 FIFO 的 Belady 异常 (+1)
    for idx in (2, 3):
        ax2.annotate(
            "Belady (+1)",
            xy=(idx + width / 2, faults_f4[idx] + 0.65),
            xytext=(idx + width / 2, faults_f4[idx] + 1.85),
            ha="center", fontsize=8.5, fontweight="bold", color="#C00000",
            arrowprops=dict(arrowstyle="->", color="#C00000", lw=1.2)
        )

    ax2.set_title("(b) Belady's Anomaly Verification (Trace Length = 12)", fontsize=11.5, fontweight="bold")
    ax2.set_xticks(x_pos)
    ax2.set_xticklabels(algos, fontsize=10)
    ax2.set_ylabel("Total Page Faults", fontsize=10.5)
    ax2.set_ylim(0, 13.0)
    ax2.grid(True, axis="y", linestyle="--", alpha=0.45)
    ax2.legend(frameon=True, fontsize=9.5, loc="upper left")

    plt.tight_layout()
    output_file = "figure_8_17_report.png"
    plt.savefig(output_file, dpi=300)
    print(f"高清对比图已生成: {output_file}")


if __name__ == "__main__":
    main()
