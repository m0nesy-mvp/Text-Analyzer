from pathlib import Path
from statistics import median
from collections import defaultdict
import hashlib
D=Path('audit')
def read(name):return (D/(name+'.txt')).read_text(encoding='utf8')
def table(header,rows):
    return '\n'.join('|'+'|'.join(map(str,r))+'|' for r in [header,['---']*len(header),*rows])+'\n'
main=defaultdict(list)
caps=defaultdict(list)
for i in range(1,4):
    for row in read('bench'+str(i)).splitlines():
        z=row.split()
        if z[:1] in (['有序'],['随机']) and len(z)==8:
            o,n,total,t,b,s,h,ok=z
            assert ok=='是'
            main[o,n,t,h].append((b,s))
        elif len(z)==7 and z[0].isdigit():caps[tuple(z[:5])].append(z[5:])
assert len(main)==27 and len(caps)==4
def spread(v):
    a=list(map(float,v))
    return (max(a)-min(a))/median(a)*100
def summary(data):
    rows=[]
    for key,v in data.items():
        assert len(v)==3
        b,s=zip(*v)
        rows.append([*key,' / '.join(b),' / '.join(s),f'{spread(b):.1f}%',f'{spread(s):.1f}%'])
    return rows
stats=[]
for i in range(2):
    a=[spread(list(zip(*v))[i]) for v in main.values()]
    stats.append(f'{min(a):.1f}%～{max(a):.1f}%，中位数 {median(a):.1f}%')
cols=['构建 1 / 2 / 3（ms）','查找 1 / 2 / 3（ms）','构建波动','查找波动']
times=defaultdict(list)
for line in read('timing').splitlines():
    o,n,m,r,b,s,h,u=line.split()
    times[int(o),int(n),int(m)].append((float(b),float(s),int(h)))
rows=[]
for (o,n,m),v in sorted(times.items(),key=lambda x:(-x[0][0],*x[0][1:])):
    b,s,h=map(median,zip(*v))
    rows.append(['有序' if o else '随机',n,{-1:'BST',0:'AVL'}.get(m,'Hash'),m if m>0 else '—',f'{n/m:.4f}' if m>0 else '—',b,s,h])
pairs=[line.split() for line in read('check').splitlines() if len(line.split())==5 and line.split()[0] in ['cat1','dog','avl','common','empty']]
assert len(pairs)==8
sha=hashlib.sha256(Path('src/main.cpp').read_bytes()).hexdigest().upper()
assert sha=='1AD9E2C0D98A220A073FD75973AFD87F5378D6882BC5C5E36205EB51E32E1A3A'
report=f"""# 文本分析与相似文档检索系统独立测试报告

内置测试 **35 项通过，0 项失败**。标准路径下，所有文档的检索排名均与 Python 全排序一致。另有 **两个可复现的失败用例**，涉及路径别名和 Windows 文本模式截断。附录保留程序的完整输出。

## 运行环境和范围

- 项目根目录为 `D:/Projects/text-analyzer`。使用工作区已有的 src 和 data，未见单独压缩包。原有未提交改动保留，测试前后 src/main.cpp 的 SHA-256 均为 `{sha}`。
- Windows 26H2，Win32NT 10.0.26300.0，Intel(R) Core(TM) Ultra 9 275HX。系统版本来自 Environment.OSVersion 和注册表，CPU 型号来自注册表 ProcessorNameString。
- `g++ --version` 首行为 `g++.exe (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r3) 16.2.0`。Python 3.13.15。原程序编译成功，编译器诊断为空，0 警告。
- 按要求使用 [stub/windows.h](../stub/windows.h)，SetConsoleOutputCP 直接返回成功。保留根目录原有 analyzer.exe，所有命令从项目根目录运行。仅验证本机 MinGW 与桩头文件组合。bench 在 data 下生成 bench_*.txt。

~~~powershell
g++ --version
g++ -std=c++17 -Wall -Wextra -O2 -Istub src/main.cpp -o audit/analyzer.exe 2> audit/compiler.log
./audit/analyzer.exe test > audit/test.txt
1..3 | ForEach-Object {{ ./audit/analyzer.exe bench > "audit/bench$_.txt" }}
"3`nthe`ndata/corpus/dog.txt`n3" | ./audit/analyzer.exe > audit/normal.txt
"3`nthe`n./data/corpus/dog.txt`n3" | ./audit/analyzer.exe > audit/alias.txt
g++ -std=c++17 -Wall -Wextra -O2 -Istub audit/mytest.cpp -o audit/mytest.exe
./audit/mytest.exe > audit/timing.txt
python -X utf8 audit/check.py > audit/check.txt
~~~

test、三轮 bench 和指定正常模式均返回 0。正常模式查词针对 sorted.txt，文件只有 a 到 h，因此 the 的三个查询值均为 0。dog.txt 的前三名为 dog2.txt、common.txt、cat1.txt，最后一个名额按文件名打破与 cat1_copy.txt 的平局。

## 自带性能实验

每轮每组独立重复 5 次取中位数。每词出现 2 次，主表哈希桶数 10007。每格从左到右按运行顺序排列，单位为毫秒。三轮所有行的一致性检查均为“是”，树高相同。波动定义为三轮极差除以三轮中位数，按打印值计算。主表构建波动为 {stats[0]}，查找波动为 {stats[1]}。极短耗时的相对波动也可能很大，三轮不足以判断小幅性能差异。

{table(['输入','不同词数','结构','树高',*cols],summary(main))}
### 固定 100000 个不同词，仅改变桶数

{table(['桶数','装填因子','非空桶','最长链','冲突数',*cols],summary(caps))}
有序输入下 BST 高度等于不同词数，AVL 高度增长很慢。随机输入下两棵树耗时处于同一量级，具体次序随轮次和规模变化。主表 Hash 在每组每轮构建和查找均最快。桶数实验中，首轮从 100003 桶增加至 200003 桶，构建从 9.174 增至 12.405 ms，因此低装填因子下不能断言构建耗时严格单调。

## 独立功能测试

[mytest.cpp](mytest.cpp) 通过宏重命名入口并包含原文件，直接调用被测实现，浮点数保留 17 位有效数字。[check.py](check.py) 独立读取文件字节，用正则 `[A-Za-z]+`、小写转换和 Counter 产生基准。词频按键集合、每个词的计数、总数、结构大小和一个未命中词核验。原始记录见 [observed.txt](observed.txt) 和 [check.txt](check.txt)。脚本继续执行以保留额外失败用例，判断结果以逐项对照为准。

|项目|方法|预期|实际|判定|
|---|---|---|---|---|
|词频|12 篇库文档、3 个项目样本、5 个边界文件及压力文件，逐词查 BST、AVL 和 4 种桶数的 Hash|完全匹配 Python|21 个文件合计 1455 个文件内不同词条均匹配|通过|
|冲突|2100 词、1200 种，桶数 1、2、7|碰撞不丢词|分别冲突 1199、1198、1193 次，全部计数正确|通过|
|空文件、纯标点|blank、punct|均为 0 词|均为 0|通过|
|单词|single 中写入 Solo 和空格|solo 一次|一致|通过|
|混合大小写|Cat caT CAT-dOg9DOG|cat 3、dog 2|一致|通过|
|文件末尾|first Last 后无分隔符|两个词各一次|一致|通过|
|原始余弦|Python 直接用计数向量，含自比与反向|绝对误差小于 1e-9|144 对最大误差 0|通过|
|TF-IDF|逐词对照权重，再对照全部有序对|绝对误差小于 1e-9|228 个权重最大误差 0，144 对余弦最大误差 2.220446049250313e-16|通过|
|相同、无交集、空文档|分别与副本、unique、empty 对照|容差内为 1、0、0 且有限|0.9999999999999999、0、0，均有限|通过|
|次数翻倍|固定 DF 和 N，逐篇复制计数和总数，再和原库逐篇比较|向量与相似度不变|228 个权重和 144 个余弦的最大变化均为 0|通过|
|最小堆|种子 7351，随机长度与重复分数，逐次和独立 std::sort 比较|分数非降，同分文件名降序弹出，最后堆空|1000 组、129044 次弹出均匹配|通过|
|Top K|12 篇逐篇查询，K 从 1 到 12，Python 按负分数、文件名升序全排序后截取|名单、顺序完全一致|144 组一致，含同分截断|通过|
|K 边界|逐篇测试 0 和 13|0 返回空，超限返回全部合格候选|24 组一致，非空查询超限返回 10 篇|通过|
|空查询、自身与空候选|检查所有 K 的返回名单和跳过数|空查询无结果，标准路径排除自身，正 K 非空查询跳过 1 篇空文档|168 组一致，共 935 个分数最大误差 1.1102230246251565e-16|通过|
|同文件路径别名|查询 ./data/corpus/dog.txt|排除 dog.txt|自身排第一，1.0000|失败|
|控制字节|before、0x1A、after 三段连续写入|两个词各一次|仅 before 一次|失败|

### TF-IDF 数值对照

按 index.txt 计入空文档，N 为 12。DF 为含该词的文档数。Python 使用 `count / total × (ln((N+1)/(DF+1)) + 1)`，以 math.fsum 累加点积和平方和，零向量返回 0。下表文件名省略 .txt。

{table(['文档 A','文档 B','Python','C++','绝对误差'],pairs)}
## 独立性能复核

用 mt19937（种子 4921）生成长度范围为 4～20 的小写英文词，每词出现 3 次。3000 词两种顺序共享词表和打乱后的查询序列。所有查询均命中。每组 7 次，每轮随机调整结构测试顺序。steady_clock 只计插入循环和查找循环，排除生成、排序、读文件、分词、容器初始化和析构。每轮核验返回频数总和，表中为中位数，末列对树表示树高，对 Hash 表示最长链。[逐轮记录](timing.txt) 依次为有序标记、不同词数、结构（-1 为 BST，0 为 AVL，正数为桶数）、轮次、构建毫秒、查找毫秒、高度或链长、校验和。

{table(['输入','不同词数','结构','桶数','装填因子','构建 ms','查找 ms','高或链长'],rows)}
- 有序退化得到复现。3000 个不同词时，BST 的树高由随机输入的 28 变为 3000，构建由 1.1963 增至 66.0156 ms，查找由 0.9947 增至 33.0149 ms。
- 随机输入下两棵树耗时接近。30000 个不同词时查找分别为 17.9192 和 17.8904 ms，不能据此认定某棵树稳定更快。
- 默认 10007 桶在独立实验中均快于两棵树。但 30000 个不同词仅用 307 桶时，最长链达 125，构建和查找都慢于两棵树。装填因子增大时本组查找中位数逐步升高，构建在低负载时有反例。结论仅适用于本机与这些输入，未测试未命中查询性能。

## 失败复现和建议

1. [main.cpp 第 1202 行](../src/main.cpp#L1202) 用字符串相等判断自身。[标准路径](normal.txt) 和 [带 ./ 的路径](alias.txt) 指向同一文件，后者返回自身。建议按文件身份或规范化路径比较，保留内容相同但属于不同文件的候选。
2. [main.cpp 第 468 行](../src/main.cpp#L468) 使用文本模式。当前 Windows 运行库读取 [ctrl.txt](ctrl.txt) 在 0x1A 提前结束。按非字母均为分隔符的要求，应读到后续 after。建议统一使用二进制读入并按 ASCII 字母分词，正常模式的重复读取逻辑也应统一。此例未在 Linux 验证。
3. [cosineMerge](../src/main.cpp#L947) 遇到空文档会向标准输出写入“有文件为空”，导致测试记录被拆行。返回值正确，Python 对照前已去除该提示。建议计算函数只返回结果，由调用方负责输出。

## 附录　原程序完整输出

"""
for name,title in [('test','自带测试'),('bench1','性能实验第一轮'),('bench2','性能实验第二轮'),('bench3','性能实验第三轮'),('normal','指定输入的正常模式')]:
    report+=f'### {title}\n\n~~~text\n{read(name)}~~~\n\n'
(D/'report.md').write_text(report,encoding='utf8')
print(stats,len(rows),len(report))
