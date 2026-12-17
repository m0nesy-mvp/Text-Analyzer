# -*- coding: utf-8 -*-
"""
读取 analyzer.exe experiment 输出的 results/reco_summary.csv，画推荐实验的答辩图表。
用法（仓库根目录）: python scripts/plot_reco_results.py
依赖: matplotlib（pip install matplotlib）；中文字体按顺序尝试 Microsoft YaHei / Noto Sans CJK SC / WenQuanYi Zen Hei。
输出: results/fig/*.png
"""
import csv, os
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib import font_manager

for f in ["Microsoft YaHei", "Noto Sans CJK SC", "WenQuanYi Zen Hei", "SimHei"]:
    if any(f == x.name for x in font_manager.fontManager.ttflist):
        plt.rcParams["font.family"] = f
        break
plt.rcParams.update({"axes.spines.top": False, "axes.spines.right": False, "axes.edgecolor": "#b8c2cc",
                     "axes.labelcolor": "#333333", "xtick.color": "#555555", "ytick.color": "#555555",
                     "axes.grid": True, "grid.color": "#e6ebf0", "grid.linewidth": 0.8, "axes.axisbelow": True,
                     "font.size": 12, "savefig.dpi": 160})
BLUE, ORANGE, AQUA, INK, MUTE = "#257de0", "#f47230", "#00b894", "#191919", "#666666"

rows = list(csv.DictReader(open("results/reco_summary.csv", encoding="utf-8")))
def get(exp, method):
    for r in rows:
        if r["experiment"] == exp and r["method"] == method:
            return r
    raise KeyError(method)
def f(r, k): return float(r[k])
os.makedirs("results/fig", exist_ok=True)
Q = rows[0]["queries"]
foot = f"Reuters-21578 子集 400 篇，每篇轮流作查询（{Q} 次），K=10，L=50；P@10/NDCG@10 以主题标签为代理相关性"

def bar_pair(ax, labels, a, b, na, nb, fmt="{:.3f}"):
    import numpy as np
    x = np.arange(len(labels)); w = 0.36
    ba = ax.bar(x - w/2 - 0.01, a, w, color=BLUE, label=na)
    bb = ax.bar(x + w/2 + 0.01, b, w, color=ORANGE, label=nb)
    for bars in (ba, bb):
        for r in bars:
            ax.annotate(fmt.format(r.get_height()), (r.get_x() + r.get_width()/2, r.get_height()),
                        ha="center", va="bottom", fontsize=10, color=INK, xytext=(0, 2), textcoords="offset points")
    ax.set_xticks(x); ax.set_xticklabels(labels); ax.grid(axis="x", visible=False)
    ax.legend(frameon=False, loc="upper left", ncols=2)

# 图 1：IDF 消融
tf, ti = get("exp1_idf", "TF+Cos Top-K"), get("exp1_idf", "TF-IDF+Cos Top-K")
fig, ax = plt.subplots(figsize=(8.6, 4.8))
keys = [("precision_at_k", "P@10"), ("ndcg_at_k", "NDCG@10"), ("recall_at_k", "Recall@10"), ("ild", "ILD")]
bar_pair(ax, [k[1] for k in keys], [f(tf, k[0]) for k in keys], [f(ti, k[0]) for k in keys], "Baseline：TF + 余弦", "Model A：TF-IDF + 余弦")
ax.set_ylim(0, 1); ax.set_title("实验 1  IDF 权重消融（Top-10）", loc="left", color=INK)
fig.text(0.01, 0.01, foot, fontsize=9, color=MUTE); fig.tight_layout(rect=(0, 0.04, 1, 1))
fig.savefig("results/fig/reco1_idf_ablation.png"); plt.close(fig)

# 图 2：MMR vs Top-K（质量指标 + 耗时分两张子图，不用双轴）
tk, mm = get("exp2_mmr", "TF-IDF Top-K"), get("exp2_mmr", "TF-IDF Top-L+MMR")
fig, (ax, ax2) = plt.subplots(1, 2, figsize=(11, 4.8), gridspec_kw={"width_ratios": [3, 1.2]})
keys = [("avg_rel_tfidf", "平均相关性"), ("ild", "ILD 多样性"), ("precision_at_k", "P@10"), ("ndcg_at_k", "NDCG@10")]
bar_pair(ax, [k[1] for k in keys], [f(tk, k[0]) for k in keys], [f(mm, k[0]) for k in keys], "Baseline：TF-IDF Top-10", "Model B：Top-50 + MMR(λ=0.7)")
ax.set_ylim(0, 1); ax.set_title("实验 2  MMR 多样性对比", loc="left", color=INK)
lat = [f(tk, "latency_us_mean")/1000, f(mm, "latency_us_mean")/1000]
sd = [f(tk, "latency_us_std")/1000, f(mm, "latency_us_std")/1000]
b = ax2.bar([0, 1], lat, 0.6, yerr=sd, color=[BLUE, ORANGE], capsize=4, error_kw={"ecolor": MUTE, "lw": 1})
for r, v in zip(b, lat):
    ax2.annotate(f"{v:.2f} ms", (r.get_x() + r.get_width()/2, 0), ha="center", va="bottom", fontsize=10, xytext=(0, 6), textcoords="offset points", color="white")
ax2.set_xticks([0, 1]); ax2.set_xticklabels(["Top-10", "MMR"]); ax2.grid(axis="x", visible=False)
ax2.set_ylabel("每次推荐耗时 (ms)"); ax2.set_title("耗时（均值±标准差）", loc="left", color=INK, fontsize=12)
fig.text(0.01, 0.01, foot + "；耗时为单查询 21 次中位数，测试机 Linux g++ -O2", fontsize=9, color=MUTE)
fig.tight_layout(rect=(0, 0.04, 1, 1)); fig.savefig("results/fig/reco2_mmr_vs_topk.png"); plt.close(fig)

# 图 3：λ 敏感性（三条线同一 0~1 量纲）
lam = [r for r in rows if r["experiment"] == "exp3_lambda"]
L = [float(r["lambda"]) for r in lam]
fig, ax = plt.subplots(figsize=(8.6, 5))
for key, name, c in [("ild", "ILD 多样性", ORANGE), ("ndcg_at_k", "NDCG@10", AQUA), ("avg_rel_tfidf", "平均相关性", BLUE)]:
    y = [f(r, key) for r in lam]
    ax.plot(L, y, color=c, lw=2, marker="o", ms=6, mec="white", mew=1.5)
    ax.annotate(name, (L[0], y[0]), xytext=(2, 9), textcoords="offset points", va="bottom", color=INK, fontsize=11)
ax.axvline(0.7, color=MUTE, lw=1, ls="--"); ax.annotate("默认 λ=0.7", (0.7, 0.97), xytext=(-4, 0), textcoords="offset points", ha="right", color=MUTE, fontsize=10)
ax.set_xlim(-0.03, 1.05); ax.set_ylim(0, 1); ax.set_xticks(L); ax.set_xlabel("λ（0：优先降低冗余　1：只看相关性）")
ax.set_title("实验 3  λ 敏感性：相关性与多样性的权衡", loc="left", color=INK)
fig.text(0.01, 0.01, foot, fontsize=9, color=MUTE); fig.tight_layout(rect=(0, 0.04, 1, 1))
fig.savefig("results/fig/reco3_lambda_tradeoff.png"); plt.close(fig)

# 图 4：λ 与耗时
fig, ax = plt.subplots(figsize=(8.6, 4.6))
y = [f(r, "latency_us_mean")/1000 for r in lam]; e = [f(r, "latency_us_std")/1000 for r in lam]
ax.errorbar(L, y, yerr=e, color=ORANGE, lw=2, marker="o", ms=6, mec="white", capsize=4, ecolor=MUTE, elinewidth=1)
base = f(tk, "latency_us_mean")/1000
ax.axhline(base, color=BLUE, lw=2); ax.annotate(f"TF-IDF Top-10：{base:.2f} ms", (1.0, base), xytext=(0, -14), textcoords="offset points", ha="right", color=INK, fontsize=10)
ax.annotate("Top-50 + MMR", (L[-1], y[-1]), xytext=(8, 0), textcoords="offset points", va="center", color=INK, fontsize=10)
ax.set_xlim(-0.03, 1.2); ax.set_ylim(0, max(y)*1.35); ax.set_xticks(L); ax.set_xlabel("λ"); ax.set_ylabel("每次推荐耗时 (ms)")
ax.set_title("实验 3  λ 不改变 MMR 的计算量，耗时差异小于查询间波动", loc="left", color=INK, fontsize=12)
fig.text(0.01, 0.01, "均值±标准差（400 个查询，每个查询 21 次取中位数）；测试机 Linux g++ -O2，换机器绝对值会变", fontsize=9, color=MUTE)
fig.tight_layout(rect=(0, 0.04, 1, 1)); fig.savefig("results/fig/reco4_lambda_latency.png"); plt.close(fig)

# 图 5：相关性-多样性曲线
fig, ax = plt.subplots(figsize=(7.4, 5.2))
xs = [f(r, "ild") for r in lam]; ys = [f(r, "avg_rel_tfidf") for r in lam]
ax.plot(xs, ys, color=ORANGE, lw=2, marker="o", ms=7, mec="white", mew=1.5)
for x, yv, l in zip(xs, ys, L):
    ax.annotate(f"λ={l:g}", (x, yv), xytext=(6, 4), textcoords="offset points", fontsize=10, color=INK)
ax.set_xlabel("ILD（越大越多样）"); ax.set_ylabel("平均相关性（越大越相关）")
ax.set_title("相关性—多样性权衡曲线", loc="left", color=INK)
fig.text(0.01, 0.01, "每个点是一个 λ 在 400 个查询上的平均值；λ=1 即普通 TF-IDF Top-10", fontsize=9, color=MUTE)
fig.tight_layout(rect=(0, 0.04, 1, 1)); fig.savefig("results/fig/reco5_rel_vs_ild.png"); plt.close(fig)
print("figures written to results/fig/")
