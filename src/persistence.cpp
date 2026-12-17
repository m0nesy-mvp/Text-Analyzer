#include "persistence.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <cstdio>

// FNV-1a 64 位校验值：逐字节 h ^= c; h *= 1099511628211。只用来发现"文件被截断/改坏"，不是加密。
static unsigned long long fnv1a(const string& s,unsigned long long h=1469598103934665603ULL)
{
    for(size_t i=0;i<s.size();i++)
    {
        h^=(unsigned char)s[i];
        h*=1099511628211ULL;
    }
    return h;
}

// 标题、标签里不能有换行和 TAB（会破坏按行解析）；标签里也不能有空格
static string cleanText(string s,bool noSpace)
{
    for(size_t i=0;i<s.size();i++)
    {
        if(s[i]=='\r'||s[i]=='\n'||s[i]=='\t'||(noSpace&&s[i]==' '))
        {
            s[i]=noSpace?'_':' ';
        }
    }
    return s;
}

static string toHex(unsigned long long v)
{
    char buf[32];
    snprintf(buf,sizeof(buf),"%016llx",v);
    return buf;
}

void ArticleStore::clear()
{
    for(size_t i=0;i<arts.size();i++)
    {
        dfRemove(arts[i].doc);
    }
    arts.clear();
    nextId=1;
}

void ArticleStore::dfAdd(const Document& d)
{
    for(size_t i=0;i<d.counts.size();i++)
    {
        df.InsertHash(d.counts[i].str);
    }
}

void ArticleStore::dfRemove(const Document& d)
{
    for(size_t i=0;i<d.counts.size();i++)
    {
        df.DecreaseHash(d.counts[i].str);
    }
}

int ArticleStore::indexOf(int id)const
{
    for(size_t i=0;i<arts.size();i++)
    {
        if(arts[i].id==id) return (int)i;
    }
    return -1;
}

int ArticleStore::addArticle(const string& path,const string& label,const string& title,string& err)
{
    for(size_t i=0;i<arts.size();i++)
    {
        if(arts[i].source==path)
        {
            err="文章已在库中（id="+to_string(arts[i].id)+"），如需更新请用 update";
            return -1;
        }
    }
    Article a;
    if(!loadDocument(path,a.doc))
    {
        err="打不开文件 "+path;
        return -1;
    }
    a.id=nextId++;
    a.source=cleanText(path,true);
    a.doc.name=a.source;
    a.label=cleanText(label.empty()?"-":label,true);
    a.title=cleanText(title.empty()?path:title,false);
    dfAdd(a.doc);
    arts.push_back(a);
    return a.id;
}

bool ArticleStore::removeArticle(int id)
{
    int k=indexOf(id);
    if(k<0) return false;
    dfRemove(arts[k].doc);
    arts.erase(arts.begin()+k);
    return true;
}

bool ArticleStore::updateArticle(int id,const string& path,string& err)
{
    int k=indexOf(id);
    if(k<0)
    {
        err="没有 id="+to_string(id)+" 的文章";
        return false;
    }
    Document d;
    if(!loadDocument(path,d))
    {
        err="打不开文件 "+path;
        return false;
    }
    dfRemove(arts[k].doc);     // 先按旧内容撤销 DF，再按新内容加上
    d.name=arts[k].doc.name;   // 文章身份（名字）不变
    arts[k].doc=d;
    dfAdd(arts[k].doc);
    return true;
}

bool ArticleStore::buildFromDir(const string& dir,string& err)
{
    ifstream idx(dir+"/index.txt",ios::binary);
    if(!idx.is_open())
    {
        err="打不开 "+dir+"/index.txt";
        return false;
    }
    clear();
    string line;
    while(getline(idx,line))
    {
        if(!line.empty()&&line.back()=='\r') line.pop_back();
        if(line.empty()) continue;
        string file,label,title;
        stringstream ss(line);
        getline(ss,file,'\t');
        getline(ss,label,'\t');
        getline(ss,title);
        if(addArticle(dir+"/"+file,label,title,err)<0)
        {
            return false;
        }
    }
    return true;
}

bool ArticleStore::save(const string& path,string& err)const
{
    string body="TEXTANALYZER-LIBRARY 1\n";
    body+="next_id "+to_string(nextId)+"\n";
    body+="count "+to_string(arts.size())+"\n";
    for(size_t i=0;i<arts.size();i++)
    {
        const Article& a=arts[i];
        body+="A "+to_string(a.id)+" "+to_string(a.doc.counts.size())+" "+to_string(a.doc.total)+"\n";
        body+="L "+a.label+"\n";
        body+="T "+a.title+"\n";
        body+="S "+a.source+"\n";
        for(size_t j=0;j<a.doc.counts.size();j++)
        {
            body+="W "+a.doc.counts[j].str+" "+to_string(a.doc.counts[j].num)+"\n";
        }
        body+="E\n";
    }
    body+="CHECKSUM "+toHex(fnv1a(body))+"\n";

    string tmp=path+".tmp";
    {
        ofstream out(tmp,ios::binary);
        if(!out.is_open())
        {
            err="无法写入 "+tmp;
            return false;
        }
        out<<body;
        out.flush();
        if(!out)
        {
            err="写入 "+tmp+" 失败（磁盘满？）";
            return false;
        }
    }
    error_code ec;
    if(filesystem::exists(path,ec))
    {
        filesystem::remove(path+".bak",ec);
        filesystem::rename(path,path+".bak",ec);   // 旧库留一份备份
        if(ec)
        {
            err="无法备份旧文件 "+path;
            return false;
        }
    }
    filesystem::rename(tmp,path,ec);
    if(ec)
    {
        err="无法把 "+tmp+" 改名为 "+path;
        return false;
    }
    return true;
}

// 逐行解析；任何一处不符合格式就整体失败（不会读入半个库）
bool ArticleStore::load(const string& path,string& err)
{
    ifstream in(path,ios::binary);
    if(!in.is_open())
    {
        err="文章库文件不存在："+path;
        return false;
    }
    stringstream all;
    all<<in.rdbuf();
    string text=all.str();
    // 先校验最后一行的 CHECKSUM
    size_t pos=text.rfind("CHECKSUM ");
    if(pos==string::npos||(pos>0&&text[pos-1]!='\n'))
    {
        err="文件缺少 CHECKSUM 行（可能被截断）";
        return false;
    }
    string body=text.substr(0,pos);
    string sum=text.substr(pos+9);
    while(!sum.empty()&&(sum.back()=='\n'||sum.back()=='\r')) sum.pop_back();
    if(sum!=toHex(fnv1a(body)))
    {
        err="校验值不符，文件内容被修改或损坏";
        return false;
    }

    stringstream ss(body);
    string line,tag;
    vector<Article> tmp;
    int nid=0,cnt=0;
    auto bad=[&](const string& why){ err="格式错误："+why; return false; };
    if(!getline(ss,line)||line!="TEXTANALYZER-LIBRARY 1") return bad("文件头不对或版本不支持");
    if(!getline(ss,line)||sscanf(line.c_str(),"next_id %d",&nid)!=1) return bad("缺少 next_id");
    if(!getline(ss,line)||sscanf(line.c_str(),"count %d",&cnt)!=1||cnt<0) return bad("缺少 count");
    for(int k=0;k<cnt;k++)
    {
        Article a;
        int terms=0,total=0;
        if(!getline(ss,line)||sscanf(line.c_str(),"A %d %d %d",&a.id,&terms,&total)!=3||terms<0||total<0)
            return bad("第 "+to_string(k+1)+" 篇文章头");
        if(a.id<=0||a.id>=nid) return bad("文章 id 越界");
        for(size_t t=0;t<tmp.size();t++) if(tmp[t].id==a.id) return bad("文章 id 重复");
        if(!getline(ss,line)||line.compare(0,2,"L ")!=0) return bad("缺少标签行");
        a.label=line.substr(2);
        if(!getline(ss,line)||line.compare(0,2,"T ")!=0) return bad("缺少标题行");
        a.title=line.substr(2);
        if(!getline(ss,line)||line.compare(0,2,"S ")!=0) return bad("缺少来源行");
        a.source=line.substr(2);
        a.doc.name=a.source;
        a.doc.total=total;
        int sumCnt=0;
        for(int t=0;t<terms;t++)
        {
            if(!getline(ss,line)) return bad("词频表不完整");
            stringstream ls(line);
            StringCount sc;
            if(!(ls>>tag>>sc.str>>sc.num)||tag!="W"||sc.num<=0) return bad("词频行："+line);
            for(size_t c=0;c<sc.str.size();c++)
                if(sc.str[c]<'a'||sc.str[c]>'z') return bad("单词含非小写字母："+sc.str);
            // 双指针余弦要求字母序且不重复
            if(!a.doc.counts.empty()&&!(a.doc.counts.back().str<sc.str)) return bad("词频表不是严格字母序："+sc.str);
            sumCnt+=sc.num;
            a.doc.counts.push_back(sc);
        }
        if(sumCnt!=total) return bad("总词数与词频之和不符（id="+to_string(a.id)+"）");
        if(!getline(ss,line)||line!="E") return bad("缺少文章结束标记 E");
        tmp.push_back(a);
    }
    if(getline(ss,line)&&!line.empty()) return bad("文章数与 count 不符");

    // 全部解析成功才替换内存中的库，并重建 DF
    clear();
    arts=tmp;
    nextId=nid;
    for(size_t i=0;i<arts.size();i++) dfAdd(arts[i].doc);
    return true;
}
