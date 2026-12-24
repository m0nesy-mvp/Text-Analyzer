# Text Analyzer：基于多数据结构的文本检索与文章推荐系统

数据结构与算法课程设计（第 24 题“文本分析”）。原始任务是：读文本文件、分词、用平衡二叉搜索树统计词频、比较文本相似度。本项目在这个基础上逐步扩展为一个小型的**基于内容的文章推荐系统**：用 TF-IDF 表示文章，用双指针算余弦相似度，用最小堆筛选候选，再用 MMR（最大边际相关性）重排序，让推荐列表在“相关”和“不重复”之间取得平衡。

全部核心数据结构和算法（BST、AVL、链地址哈希表、最小堆、归并排序、TF-IDF、余弦相似度、MMR、文件持久化）都是自己用 C++ 写的，没有调用任何第三方推荐或检索库。

## 目录

- [经典算法与本项目自己完成的部分](#经典算法与本项目自己完成的部分)
- [系统架构](#系统架构)
- [技术栈](#技术栈)
- [数据结构与算法](#数据结构与算法)
- [推荐算法完整流程](#推荐算法完整流程)
- [编译与运行](#编译与运行)
- [实验与复现](#实验与复现)
- [前端演示（算法可视化平台）](#前端演示算法可视化平台)
- [复杂度分析](#复杂度分析)
- [已知局限](#已知局限)
- [参考文献](#参考文献)

## 经典算法与本项目自己完成的部分

| 类别 | 内容 |
|---|---|
| **经典算法（不是本项目原创）** | BST、AVL 树及四种旋转、链地址法哈希表、djb2 哈希函数、二叉堆、归并排序、TF-IDF（平滑 IDF 形式与 scikit-learn 的 `smooth_idf` 相同）、余弦相似度、MMR（Carbonell & Goldstein, 1998）、ILD（Ziegler 等, 2005）、NDCG（Järvelin & Kekäläinen, 2002）、FNV-1a 校验 |
| **本项目自己实现的部分** | 以上所有结构和算法的 C++ 代码；三种结构统计结果一致性校验；BST/AVL/哈希表性能实验；双指针稀疏向量余弦（利用 AVL 中序遍历天然字母序）；DF 表复用自写哈希表并支持增量更新（新增 `DecreaseHash`）；MMR 中“最大冗余度缓存”的实现；文章库文本存储格式与校验；三个推荐实验的设计、指标计算和数据导出；离线演示网页 |
| **本项目的组合方式** | 把上面的模块按 CBF（基于内容的推荐）流程串起来：TF-IDF → 双指针余弦 → 最小堆 Top-L → MMR → Top-K，并用统一的同分规则保证 λ=1 时与普通 Top-K 完全一致 |

## 系统架构

```mermaid
flowchart LR
  subgraph 数据
    T[data/*.txt 文本] --> TP
    R[data/reuters 400 篇] --> P
    P[(data/library.txt 文章库)]
  end
  TP[文本预处理 text_processing] --> DS[BST / AVL / 哈希表]
  DS --> RT[检索与词频 retrieval + merge_sort]
  RT --> SIM[相似度 similarity: TF-IDF + 双指针余弦]
  P <--> PS[持久化 persistence: 保存/读入/增删改, DF 增量更新]
  PS --> SIM
  SIM --> REC[推荐 recommendation: 最小堆 Top-L + MMR]
  REC --> EXP[实验 experiments]
  EXP --> CSV[results/*.csv *.json + 图]
  EXP --> JS[web/data/recommend_data.js]
  JS --> WEB[旧版离线网页 web/legacy/文本分析演示.html]
  TP -. em++ 编译成 WebAssembly .-> VIS[算法可视化平台 web/index.html]
  REC --> CLI[命令行 main.cpp]
```

如果 Markdown 查看器不支持 mermaid，可以看这张文字版：

```
文本文件 ─► 分词(text_processing) ─► BST / AVL / 哈希表 ─► 词频表(字母序)
                                                          │
文章库 data/library.txt ◄──► persistence(保存/读入/增删改, DF 增量更新)
                                                          │
                     similarity：TF-IDF 向量 + 双指针余弦 ◄─┘
                                   │
            recommendation：最小堆 Top-L ─► MMR 贪心重排 ─► Top-K
                                   │
            experiments：三组实验 ─► results/*.csv/json、results/fig/*.png
                                   └► web/data/recommend_data.js ─► 网页推荐页
```

### 代码模块（include/ 放声明，src/ 放实现）

| 模块 | 文件 | 职责 |
|---|---|---|
| Text Processing | `text_processing.h/.cpp` | `StringCount`、`readWords`（二进制读文件分词）、`splitWords` |
| Data Structures | `bst.*`、`avl.*`、`hash_table.*`、`min_heap.*` | 二叉排序树、AVL、链地址哈希表（含 `DecreaseHash`）、最小堆与统一同分规则 `worse` |
| Retrieval | `retrieval.*`、`merge_sort.*` | `Document`、`countWords`、`loadCorpus`、`sameFile`；稳定归并排序 Top N |
| Similarity | `similarity.*` | `cosineWeight`（双指针）、`buildDF`、`idf`、`toTfIdf`、`toTf` |
| Recommendation | `recommendation.*` | 原 `topK`；`RecoIndex`、`retrieveTop`（Top-L）、`mmrRerank`、指标、共同关键词 |
| Persistence | `persistence.*` | `ArticleStore`：建库、保存、读入、增删改 |
| Experiments | `benchmark.*`、`experiments.*` | BST/AVL/哈希性能实验（原样保留）；推荐实验 1~3 和前端数据导出 |
| Trace | `trace.h/.cpp` | 可选执行轨迹记录 `TRACE(...)`；命令行中关闭（`g_trace == nullptr`），只给网页动画用 |
| Web Engine | `src/web/web_engine.cpp` | 只在 `scripts/build_web.sh` 中编译成 WebAssembly：把核心函数包装成网页可调用的接口，返回 JSON |
| Interface | `main.cpp`、`tests.*`、`web/` | 命令行各模式、集成测试、可视化网页 |

## 技术栈

- C++17（`std::filesystem` 用于判断同一文件、建目录、改名），只用标准库；Windows 下用 WinLibs/MinGW-w64 g++ 编译
- Git 分支开发（`feature/*`）
- 前端：原生 HTML / CSS / JavaScript（无框架、不联网），核心算法由 C++ 经 Emscripten 编译成 WebAssembly 后直接调用
- 图表与数据准备：Python 3 + matplotlib（只用于画图和一次性抽取语料，不参与推荐计算）

## 数据结构与算法

| 结构 / 算法 | 用在哪里 | 说明 |
|---|---|---|
| BST `BiSortTree` | 词频统计对照 | 有序输入退化成链表，树高 = 不同单词数 |
| AVL `AVLTree` | 词频统计、得到字母序词频表 | 插入后自底向上 `adjustAVL`，LL/RR/LR/RL 四种旋转；递归返回新根，不用 parent 指针 |
| 哈希表 `HashTable` | 词频统计、DF 表 | djb2 + 取模 10007，链地址法头插；`DecreaseHash` 支持删除文章时 DF-1 |
| 归并排序 `mergeSort` | 高频词 Top N | 稳定排序，同频词保持字母序 |
| 最小堆 `MinHeap` | Top-K 检索、Top-L 候选 | 堆顶是“目前入选的最差者”，容量 K，新元素比堆顶好才替换 |
| TF-IDF | 文章向量 | TF = 次数/总词数，IDF = ln((N+1)/(DF+1)) + 1 |
| 双指针余弦 | 所有相似度 | 两个词频表都按字母序，一次归并扫描求点积，O(n+m) |
| MMR | 推荐重排序 | MMR = λ·Relevance − (1−λ)·MaxRedundancy，贪心逐篇选择 |

## 推荐算法完整流程

1. **输入**：当前阅读的文章 q 和文章库（`data/library.txt`，没有时从 `data/reuters` 自动建库）。
2. **TF-IDF**：`buildRecoIndex` 为每篇文章算一次 TF-IDF 向量（字母序 `vector<WordWeight>`），缓存在 `RecoIndex` 里，之后所有推荐直接使用。
3. **双指针余弦**：`retrieveTop` 用 `cosineWeight` 算 q 与其余每篇文章的相关性；跳过 q 自己和空文章（零向量）。
4. **Top-L 候选**：同一个循环里用容量为 L 的 `MinHeap` 留下最相关的 L 篇（默认 L=50），按相关性降序，同分按文件名升序。
5. **MMR 重排序**（`mmrRerank`）：
   - 第 1 轮选相关性最高的候选；
   - 之后每轮对剩余候选计算 `λ·rel − (1−λ)·maxRed`，选最高的（同分按文件名）；
   - `maxRed[i]` 缓存“候选 i 与已选集合的最大相似度”，每选中一篇只需算一次 `sim(i, 新选中)` 并取 max；
   - 选满 K 篇或候选用完为止，候选中重复的文章会先去重。
6. **输出 Top-K**（默认 K=10），直接保留 MMR 的选择顺序，不再排序。

参数处理：K ≤ 0 返回空；L < K 时按 L=K；λ 截断到 [0,1]；候选不足 K 篇时有几篇返回几篇。λ=1 时得分就是相关性，同分规则与 Top-K 相同，所以结果与普通 Top-K 完全一致（测试对 400 个查询逐一验证）；λ=0 时第 2 篇起只看冗余度。

## 编译与运行

在仓库根目录（Windows PowerShell）：

```powershell
.\build.bat                          # 编译出 analyzer.exe（等价于下面这条命令）
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude (Get-ChildItem src\*.cpp).FullName -o analyzer.exe
```

Linux / macOS：`g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/*.cpp -o analyzer`

| 命令 | 作用 |
|---|---|
| `.\analyzer.exe` | 原有交互演示：词频、BST/AVL 树高、三种结构查找、TF-IDF 对照、Top K 检索 |
| `.\analyzer.exe test` | 集成测试（76 项：原有 40 项 + 持久化 18 项 + MMR 18 项） |
| `.\analyzer.exe bench` | BST / AVL / 哈希表 性能实验 |
| `.\analyzer.exe lib build [目录]` | 从 `data/reuters`（或指定目录）建文章库并保存到 `data/library.txt` |
| `.\analyzer.exe lib list` | 列出文章库 |
| `.\analyzer.exe lib add <文件> [标签] [标题]` | 新增文章（DF 增量更新并保存） |
| `.\analyzer.exe lib update <id> <文件>` / `lib remove <id>` | 修改 / 删除文章 |
| `.\analyzer.exe recommend <id> [K] [L] [λ]` | 对 id 号文章做推荐，Baseline 与 MMR 上下对比 |
| `.\analyzer.exe experiment [重复次数]` | 推荐实验 1~3，写 `results/` 和 `web/data/recommend_data.js` |

中文显示乱码时先运行 `chcp 65001`。

## 实验与复现

### 文章库（真实文本）

原来的 `data/corpus` 只有 12 篇小文档，L=50 时候选不够，没法做推荐实验。所以推荐实验使用 **Reuters-21578（ApteMod 版）新闻语料**的一个固定子集：training 划分中只带一个主题标签的文章，选 10 个主题（earn、acq、crude、trade、money-fx、interest、ship、sugar、coffee、gold），正文不少于 60 词，每个主题用 `random.Random(2026)` 抽 40 篇，共 400 篇。抽取脚本是 `scripts/prepare_reuters.py`，数据来自 NLTK 打包的版本（`nltk_data` 仓库中的 `reuters.zip`）。注意：这是新闻，不是学术论文，所以推荐页叫“文章推荐”；Reuters-21578 只允许研究用途分发，使用时需注明 “Reuters-21578, Distribution 1.0”。

主题标签是数据集原有的人工标注，与本程序的算法无关，所以可以作为**代理**相关性标签（与当前文章同主题算相关）来计算 Precision@10、Recall@10、NDCG@10。它只表示“主题相同”，不等于读者真正觉得有用；平均余弦相似度也不是推荐准确率。

### 实验设置

- 每篇文章轮流作为“当前阅读文章”，共 400 个查询；K=10，L=50；实验没有随机操作，质量指标完全确定。
- 耗时：每个查询、每种方法重复 21 次取中位数，再对 400 个查询求均值、标准差、P95；只计第 3~6 步，不含读库和建索引。
- 测试机：Linux 虚拟机，Intel Xeon 2.30GHz，g++ 13，`-O2`。完整实验跑了两次，质量指标完全相同，平均耗时相差不到 1%。在你的电脑上重跑会得到不同的耗时绝对值。

### 结果（`results/reco_summary.csv`）

| 方法 | P@10 | NDCG@10 | 平均相关性 (TF-IDF 余弦) | ILD | 列表内主题数 | 耗时 (ms) |
|---|---|---|---|---|---|---|
| TF + 余弦 Top-10 | 0.520 | 0.568 | 0.260 | 0.716 | 3.50 | 0.84 |
| TF-IDF + 余弦 Top-10 | 0.686 | 0.719 | 0.284 | 0.713 | 2.66 | 0.85 |
| Top-50 + MMR λ=0.7 | 0.631 | 0.673 | 0.268 | 0.791 | 3.72 | 2.12 |

λ 敏感性（Top-50 + MMR）：

| λ | 0 | 0.2 | 0.4 | 0.6 | 0.7 | 0.8 | 1.0 |
|---|---|---|---|---|---|---|---|
| 平均相关性 | 0.183 | 0.187 | 0.200 | 0.253 | 0.268 | 0.277 | 0.284 |
| ILD | 0.877 | 0.876 | 0.870 | 0.819 | 0.791 | 0.763 | 0.713 |
| P@10 | 0.413 | 0.431 | 0.463 | 0.573 | 0.631 | 0.672 | 0.686 |
| 耗时 (ms) | 2.07 | 2.05 | 2.05 | 2.08 | 2.11 | 2.17 | 2.24 |

结论（只针对这个 400 篇语料）：

1. **IDF 有用**：加 IDF 后 P@10 从 0.520 升到 0.686，254 个查询变好、33 个变差、113 个不变。原因是本项目没有去停用词，TF 余弦被 the、of、said 这类词主导；IDF 把它们降权。ILD 几乎不变（0.716 对 0.713）。
2. **MMR 换来多样性，付出相关性**：λ=0.7 时 ILD 从 0.713 升到 0.791（393/400 个查询升高），列表覆盖的主题从 2.66 个增加到 3.72 个；代价是平均相关性从 0.284 降到 0.268，P@10 从 0.686 降到 0.631。主题标签把“同主题”当作相关，而 MMR 正是在把不同主题的文章换进来，所以 P@10 下降是预期中的，不能据此说 MMR“更好”或“更差”，要看应用更需要哪一边。例外：acq、ship 两个主题 MMR 的 P@10 反而更高（0.29→0.47、0.44→0.48）。
3. **λ 的影响不是线性的**：λ 从 0 到 0.4 几乎没变化，0.4 到 0.8 变化最大。因为相关性大多在 0.2~0.3，而冗余度经常更大，λ 小时冗余项占主导。
4. **耗时**：MMR 约是普通 Top-K 的 2.5 倍（2.1 ms 对 0.84 ms），多出的是 Top-50 内部约 405 次相似度计算。λ 不改变计算次数（固定 405 次）；λ 越大耗时略高，是因为 λ 大时选中的文章更长（平均 345 词对 λ=0 时 234 词），双指针的代价与向量长度成正比。这个差别小于查询之间的波动（标准差约 0.5 ms）。

### 复现

```powershell
.\analyzer.exe lib build            # 可选：重建 data/library.txt（不存在时 experiment 会自动建）
.\analyzer.exe experiment           # 约 4 分钟；想快一点可用 .\analyzer.exe experiment 5
python scripts\plot_reco_results.py # 需要 matplotlib，画 results\fig\reco*.png
```

重新抽取语料（一般不需要）：下载 `https://raw.githubusercontent.com/nltk/nltk_data/gh-pages/packages/corpora/reuters.zip` 并解压，运行 `python scripts\prepare_reuters.py <解压后的 reuters 目录> data\reuters`。

| 输出 | 内容 |
|---|---|
| `results/reco_per_query.csv` | 每个查询、每种方法的全部指标 |
| `results/reco_summary.csv`、`results/reco_summary.json` | 汇总（均值、标准差、P95） |
| `results/fig/reco1_idf_ablation.png` | 实验 1 |
| `results/fig/reco2_mmr_vs_topk.png` | 实验 2 |
| `results/fig/reco3_lambda_tradeoff.png`、`reco4_lambda_latency.png`、`reco5_rel_vs_ild.png` | 实验 3 |
| `docs/拓展模块说明.md` 第 5 节 | 原有 BST/AVL/哈希表性能实验（未改动） |

## 前端演示（算法可视化平台）

**打开方式**：双击 `web/index.html`（Chrome / Edge，不联网、不用装任何东西）。左侧菜单分三组：系统总览、文本分析与数据结构、文章推荐算法；总览页右上角“开始演示”按系统的实际执行顺序带着走一遍。

**原理：网页直接运行项目的 C++ 代码。** `scripts/build_web.sh` 用 Emscripten（em++）把 `src/` 下的核心模块（分词、BST、AVL、哈希表、归并排序、最小堆、TF-IDF、余弦、MMR、文章库）和 `src/web/web_engine.cpp` 一起编译成 `web/engine/analyzer_engine.js`（WebAssembly，单文件，内嵌 `data/reuters` 400 篇和 `results/reco_summary.json`）。网页里的所有数字都由这些 C++ 函数算出，JavaScript 只负责显示，没有重写任何算法。

**动画与代码一一对应：执行轨迹 TRACE。** 核心代码里加了 `TRACE(...)` 记录点（`include/trace.h`），例如 AVL 的每次比较、`adjustAVL` 的高度/BF、失衡类型和每次旋转，哈希的桶号、每个链表结点比较、头插，归并的每次取左/取右，余弦双指针的每一步，堆的每次 push/pop/交换，MMR 每一轮每个候选的得分与冗余度缓存更新。命令行程序里 `g_trace` 永远是 `nullptr`，`TRACE` 只是一次指针判断，输出与改动前逐字节相同（见验收记录）。网页调用某个函数时临时打开记录，C++ 执行完把步骤列表以 JSON 返回，播放器（播放 / 暂停 / 单步 / 上一步 / 速度 / 重置）逐步回放；最后一帧总是 C++ 返回的真实最终结构。

| 页面 | 调用的 C++ | 能做什么 |
|---|---|---|
| 系统总览 | `ta_init`（`ArticleStore::buildFromDir`） | 文章库统计、可点击的流程图（BST/AVL/哈希画成可替换的分支）、算法列表、最近一次实验结果 |
| 文本预处理与分词 | `readWords` + `countWords` | 输入文字 / 导入 .txt / 载入文章库原文；逐字节扫描动画（当前字节、缓冲区 w、out）；字母序单词表 |
| 单词表与归并排序 | `mergeSort` | 拆分区间、左右两段、i/j 双指针、tmp 数组、写回；说明为什么稳定 |
| BST / AVL | `InsertBST/SearchBST`、`InsertAVL/SearchAVL` | 插入 / 查找路径；AVL 显示每个结点的高度和 BF，LL/RR/LR/RL 失衡与旋转逐步演示 |
| 哈希表 | `HashTable`（djb2） | 选桶数（5~31）看冲突；插入、查找、删除（`DecreaseHash`）；哈希值和桶号来自 C++ |
| 三种结构对比 | `writeBenchFile` + 三种结构 | 升序 / 降序 / 随机输入下的耗时、树高、比较次数、ASL、旋转、冲突 |
| CBF 概览 / TF-IDF | `toTfIdf`、`idf`、DF 哈希表 | 每个词的 TF、DF、IDF、权重；TF 与 TF-IDF 排名对比 |
| 余弦相似度 | `cosineWeight` | 两篇文章的字母序向量，i/j 指针逐步移动、乘积、点积、模长、最终公式 |
| Top-L 最小堆 | `retrieveTop` + `MinHeap` | 每篇候选与堆顶比较（放入 / 替换 / 淘汰）、上浮下沉、完全二叉树与数组两种视图 |
| MMR | `mmrRerank` | 每一轮每个候选的相关度、最大冗余度、扣分、MMR 得分；拖动 λ 立即重新计算 |
| 推荐结果对比 | `recommendTopK` / `recommendMMR` / `sharedKeywords` | 普通 Top-K 与 Top-L+MMR 并排；平均相关度、ILD、主题覆盖；推荐理由 |

说明：
- 浏览器里的耗时是 WebAssembly 实测，和原生 `analyzer.exe` 不同；浏览器计时精度约 0.1 ms，更短的显示为“< 0.1 ms”。比较次数、树高等计数与机器无关。
- 实验分析（实验 1~3）和文章库的增删改不在网页里做，仍用命令行 `analyzer.exe experiment` / `analyzer.exe lib ...`；总览页只读取 `results/reco_summary.json` 显示结果。
- 旧版单文件网页移到了 `web/legacy/文本分析演示.html`（其中分词、旋转等动画是 JavaScript 重写的教学动画，推荐页读取 `web/data/recommend_data.js`）。

**重新构建网页引擎**（只有改了 C++ 代码才需要，仓库里已经带着构建好的 `web/engine/analyzer_engine.js`）：

```bash
# 需要 Emscripten（https://emscripten.org），在仓库根目录：
source <emsdk 目录>/emsdk_env.sh
sh scripts/build_web.sh
```

## 复杂度分析

记 N = 文章数，n、m = 两篇文章的不同词数，V̄ = 平均不同词数，K、L 如上。

| 操作 | 理论复杂度 | 说明 |
|---|---|---|
| AVL 插入 / 查找 | O(log D) 次字符串比较 | D 为不同单词数 |
| 哈希插入 / 查找 | 期望 O(1+α) | α = 不同词数 / 桶数 |
| 双指针余弦 | O(n+m) | 要求两边字母序 |
| 建索引（TF-IDF 向量） | O(Σ V) 次哈希查 DF | 每篇文章一次，推荐时不再计算 |
| Top-K / Top-L 筛选 | O(N·V̄ + N log L) | 相似度计算占主导；堆只负责挑选 |
| MMR 重排（带缓存） | O(K·L·V̄) | 相似度计算 Σ(L−k) ≤ K·L 次；不缓存时每轮重算与全部已选文章的相似度，要 O(K²·L) 次 |
| 一次 MMR 推荐 | O(N·V̄ + N log L + K·L·V̄) | |
| 持久化 保存 / 读入 | O(Σ V) | 读入后 DF 重新累加 |
| 新增 / 删除 / 修改一篇 | O(V) 次哈希操作 + O(N) 找 id | DF 增量更新，不用重建 |

实测耗时见上表。理论复杂度只说明增长趋势；实际耗时还受常数、缓存、向量长度、机器负载影响（例如 λ 不同时计算次数相同，耗时却略有差别）。

## 已知局限

- 文章库只有 400 篇新闻，不是学术文献；主题标签只能当作代理相关性，没有真实用户反馈。
- 分词只认英文字母，不处理数字、连字符、词形还原，没有停用词表（关键词里会出现 the）。
- 推荐时对全库线性扫描（没有倒排索引），N 很大时会慢；`indexOf` 也是线性查找。
- 网页推荐页只有 λ = 0, 0.1, …, 1.0 这 11 个预先算好的结果；网页显示的耗时是导出数据那台机器测的。
- 哈希表桶数固定 10007，没有自动扩容。
- BST 有序输入时递归深度等于单词数，大规模会爆栈（性能实验因此只测到 5000）。
- 文章库文件是自定义文本格式，不是 JSON；校验值只用于发现损坏，不防恶意篡改。

## 参考文献

1. G. M. Adelson-Velsky, E. M. Landis. An algorithm for the organization of information. *Soviet Mathematics Doklady*, 1962.
2. T. H. Cormen, C. E. Leiserson, R. L. Rivest, C. Stein. *Introduction to Algorithms* (3rd ed.). MIT Press, 2009.（二叉堆、归并排序、散列表）
3. K. Spärck Jones. A statistical interpretation of term specificity and its application in retrieval. *Journal of Documentation*, 28(1), 1972.
4. G. Salton, C. Buckley. Term-weighting approaches in automatic text retrieval. *Information Processing & Management*, 24(5), 1988.
5. J. Carbonell, J. Goldstein. The use of MMR, diversity-based reranking for reordering documents and producing summaries. *SIGIR 1998*.
6. C.-N. Ziegler, S. M. McNee, J. A. Konstan, G. Lausen. Improving recommendation lists through topic diversification. *WWW 2005*.
7. K. Järvelin, J. Kekäläinen. Cumulated gain-based evaluation of IR techniques. *ACM TOIS*, 20(4), 2002.
8. M. J. Pazzani, D. Billsus. Content-based recommendation systems. In *The Adaptive Web*, Springer, 2007.
9. D. D. Lewis. Reuters-21578 text categorization test collection, Distribution 1.0.
