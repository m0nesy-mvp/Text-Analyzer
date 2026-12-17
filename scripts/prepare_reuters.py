# -*- coding: utf-8 -*-
"""
从 Reuters-21578 (ApteMod, NLTK 打包版) 中抽取一个固定的小型文章库，供推荐实验使用。

数据来源: https://raw.githubusercontent.com/nltk/nltk_data/gh-pages/packages/corpora/reuters.zip
版权说明: Reuters Ltd. 与 Carnegie Group 允许"仅用于研究目的"的自由分发，
          使用时需注明 "Reuters-21578, Distribution 1.0"。

抽取规则（固定，可复现）:
  1. 只用 training 划分里"只有一个类别标签"的文章（单标签，方便当作相关性标签）；
  2. 选 10 个类别: earn acq crude trade money-fx interest ship sugar coffee gold；
  3. 正文（按本项目分词规则：连续英文字母为一个词）不少于 60 个词；
  4. 每类按文件编号排序后，用 random.Random(2026) 抽 40 篇，共 400 篇。

用法: python scripts/prepare_reuters.py <解压后的 reuters 目录> data/reuters
输出: data/reuters/<类别>_<编号>.txt（原文，第一行是标题）和 data/reuters/index.txt
      index.txt 每行: 文件名 <TAB> 标签 <TAB> 标题
"""
import os, re, sys, random

TOPICS = ["earn", "acq", "crude", "trade", "money-fx", "interest",
          "ship", "sugar", "coffee", "gold"]
PER_TOPIC = 40
MIN_WORDS = 60
SEED = 2026

def main(src, dst):
    single = {t: [] for t in TOPICS}
    for line in open(os.path.join(src, "cats.txt"), encoding="latin-1"):
        p = line.split()
        if len(p) == 2 and p[0].startswith("training/") and p[1] in single:
            single[p[1]].append(p[0])
    os.makedirs(dst, exist_ok=True)
    rng = random.Random(SEED)
    rows = []
    for t in TOPICS:
        ok = []
        for fid in sorted(single[t], key=lambda s: int(s.split("/")[1])):
            text = open(os.path.join(src, fid), encoding="latin-1").read()
            text = text.replace("&lt;", "<").replace("&gt;", ">").replace("&amp;", "&")
            if len(re.findall(r"[A-Za-z]+", text)) >= MIN_WORDS:
                ok.append((fid, text))
        pick = rng.sample(ok, PER_TOPIC)
        pick.sort(key=lambda x: int(x[0].split("/")[1]))
        for fid, text in pick:
            name = "%s_%s.txt" % (t, fid.split("/")[1])
            lines = text.strip("\n").split("\n")
            title = " ".join(lines[0].split()).title()
            with open(os.path.join(dst, name), "w", encoding="ascii", errors="replace", newline="\n") as f:
                f.write(text.strip() + "\n")
            rows.append((name, t, title))
    with open(os.path.join(dst, "index.txt"), "w", encoding="ascii", errors="replace", newline="\n") as f:
        for r in rows:
            f.write("\t".join(r) + "\n")
    print("wrote", len(rows), "articles to", dst)

if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
