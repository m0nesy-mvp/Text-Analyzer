import re,math,random,string,subprocess,itertools
from collections import Counter,defaultdict
from pathlib import Path
from statistics import median
out=Path("audit")
def read(p):return Path(p).read_text(encoding="utf8")
docs=["data/corpus/"+s for s in read("data/corpus/index.txt").split()]
rng=random.Random(731)
keys=[''.join(rng.choices(string.ascii_letters,k=10)) for _ in range(1200)]
sample=keys+keys[:600]+keys[:300]
rng.shuffle(sample)
files=docs+['data/'+s+'.txt' for s in ['sorted','test1','test2']]
for name,s in dict(blank='',punct='!?.,:;--',single='Solo ',mixed='Cat caT CAT-dOg9DOG',tail='first Last',stress='9-_'.join(sample),ctrl='before\x1aafter').items():
    p=out/(name+'.txt')
    p.write_bytes(s.encode())
    files.append(p.as_posix())
def count(p):return Counter(x.decode().lower() for x in re.findall(rb'[A-Za-z]+',Path(p).read_bytes()))
C={p:count(p) for p in files}
df=Counter(x for p in docs for x in C[p])
V={p:{x:n/sum(C[p].values())*(math.log((len(docs)+1)/(df[x]+1))+1) for x,n in C[p].items()} for p in docs}
def cos(a,b):
    norm=lambda v:math.sqrt(math.fsum(x*x for x in v.values()))
    return math.fsum(v*b.get(x,0) for x,v in a.items())/(norm(a)*norm(b)) if a and b else 0.
P={(p,q):cos(V[p],V[q]) for p in docs for q in docs}
with (out/'observed.txt').open('wb') as f:subprocess.run(['audit/mytest.exe',*files],stdout=f,check=True)
F,W,A,B,T,H={},defaultdict(dict),{}, {},{},[]
for row in read(out/'observed.txt').replace('有文件为空\n','').splitlines():
    tag,x,*z=row.split()
    if tag=='F':p=x;F[p]=list(map(int,z))
    if tag=='W':W[p][x]=list(map(int,z))
    if tag=='V':A[x,z[0]]=list(map(float,z[1:]))
    if tag=='P':B[x,z[0]]=list(map(float,z[1:]))
    if tag=='T':T[x,int(z[0])]=(int(z[1]),z[2::2],list(map(float,z[3::2])))
    if tag=='H':H.append(int(z[0]))
for p,c in C.items():
    ok=F[p][:7]==[sum(c.values())]+[len(c)]*6 and W[p]=={x:[c[x]]*6 for x in set(c)|{'absentprobe'}}
    print(p,sum(c.values()),len(c),F[p],ok)
    if not ok:print(W[p])
    if p!='audit/ctrl.txt':assert ok
assert len(H)==1000
print('heap',len(H),sum(H),'words',sum(len(C[p]) for p in files[:-1]))
assert set(A)=={(p,x) for p in docs for x in V[p]} and B.keys()==P.keys()
def check(label,errors):
    e=list(errors)
    assert all(math.isfinite(x) and abs(x)<1e-9 for x in e)
    print(label,len(e),max(map(abs,e)))
check('weights',(a-V[p][x] for (p,x),(a,b) in A.items()))
check('double weights',(a-b for a,b in A.values()))
check('raw',(a-cos(C[p],C[q]) for (p,q),(a,b,c) in B.items()))
check('weighted',(b-P[k] for k,(a,b,c) in B.items()))
check('double scores',(b-c for a,b,c in B.values()))
for x,y in [('cat1','cat2'),('dog','dog2'),('avl','bst'),('common','dog'),('cat1','cooking'),('cat1','cat1_copy'),('cat1','unique'),('empty','dog')]:
    k=tuple('data/corpus/'+s+'.txt' for s in (x,y))
    print(x,y,P[k],B[k][1],abs(P[k]-B[k][1]))
errors=[]
for p,k in itertools.product(docs,range(14)):
    skip,names,scores=T[p,k]
    rank=sorted((q for q in docs if p!=q and C[q] and C[p]),key=lambda q:(-P[p,q],q))[:k]
    assert names==rank and skip==(1 if C[p] and k else 0),(p,k,names,rank)
    errors.extend(s-P[p,q] for s,q in zip(scores,names,strict=True))
check('top scores',errors)
print('top',len(T))
times=defaultdict(list)
for line in read(out/'timing.txt').splitlines():
    o,n,m,r,b,s,h,u=line.split()
    times[o,n,m].append((float(b),float(s),int(h),int(u)))
for key,v in sorted(times.items()):
    assert len(v)==7
    print(key,*map(median,zip(*v)))

