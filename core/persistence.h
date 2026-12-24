#ifndef PERSISTENCE_H
#define PERSISTENCE_H

// 文章库：保存、读入、增删改
// 文件格式：
//   TEXTANALYZER-LIBRARY 1
//   next_id 401
//   count 400
//   A <id> <不同词数> <总词数>      每篇文章一个块
//   L <标签>
//   T <标题>
//   S <来源文件路径>
//   W <单词> <次数>                 按字母序，共"不同词数"行
//   E
//   CHECKSUM <前面所有内容的 FNV-1a 校验值，16 进制>
// DF 和 TF-IDF 不存，读入后重新算
#include "retrieval.h"
#include "hash_table.h"

struct Article{
    int id=0;
    string title;
    string label;
    string source;
    Document doc;
};

class ArticleStore
{
    public:
    ArticleStore():df(10007){}
    ArticleStore(const ArticleStore&) = delete;
    ArticleStore& operator=(const ArticleStore&) = delete;

    // 读 dir/index.txt，每行：文件名<TAB>标签<TAB>标题
    bool buildFromDir(const string& dir,string& err);
    // 先写临时文件再替换，中途断电也不会毁掉旧库
    bool save(const string& path,string& err)const;
    // 失败返回 false，内存里的库不变
    bool load(const string& path,string& err);

    // 返回新 id；重复添加返回 -1
    int addArticle(const string& path,const string& label,const string& title,string& err);
    bool removeArticle(int id);
    bool updateArticle(int id,const string& path,string& err);

    int size()const{ return (int)arts.size(); }
    const vector<Article>& articles()const{ return arts; }
    const HashTable& dfTable()const{ return df; }
    int indexOf(int id)const;          // 没有返回 -1
    void clear();

    private:
    void dfAdd(const Document& d);     // 加入文章：每个不同单词 DF+1
    void dfRemove(const Document& d);  // 移除文章：每个不同单词 DF-1
    vector<Article> arts;
    HashTable df;
    int nextId=1;
};

#endif
