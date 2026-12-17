#ifndef PERSISTENCE_H
#define PERSISTENCE_H

// 模块：数据持久化（Persistence）——文章库的保存、恢复、增删改
//
// 文件格式（纯文本，版本号 1），只保存"数据"，不保存任何内存指针：
//   TEXTANALYZER-LIBRARY 1
//   next_id 401
//   count 400
//   A <id> <不同词数> <总词数>      每篇文章一个块
//   L <标签>
//   T <标题>
//   S <来源文件路径>
//   W <单词> <次数>                 按字母序，共"不同词数"行
//   E
//   ...
//   CHECKSUM <前面所有内容的 FNV-1a 校验值，16 进制>
//
// DF 表、TF-IDF 向量都是"派生数据"，不写进文件：读入后由词频表重新算出，
// 所以文件里不会出现"词频改了、DF 忘了改"这种不一致。
// 内存里的 DF 表在增、删、改文章时做增量更新（HashTable::InsertHash / DecreaseHash）。
#include "retrieval.h"
#include "hash_table.h"

struct Article{
    int id=0;
    string title;
    string label;
    string source;     // 来源文件路径
    Document doc;      // doc.name = 来源路径，doc.counts 字母序词频表
};

class ArticleStore
{
    public:
    ArticleStore():df(10007){}
    ArticleStore(const ArticleStore&) = delete;
    ArticleStore& operator=(const ArticleStore&) = delete;

    // 从目录建库：dir/index.txt 每行 "文件名<TAB>标签<TAB>标题"（标签、标题可省略）
    bool buildFromDir(const string& dir,string& err);
    // 保存：先写 path.tmp，写完再替换正式文件（旧文件改名为 path.bak），写一半断电也不会毁掉旧库
    bool save(const string& path,string& err)const;
    // 读入：文件缺失、格式错误、校验值不符都返回 false 并给出原因，当前内存中的库保持不变
    bool load(const string& path,string& err);

    // 新增一篇文章（读文件），返回新 id；来源路径已在库中则拒绝（重复），返回 -1
    int addArticle(const string& path,const string& label,const string& title,string& err);
    // 删除，id 不存在返回 false
    bool removeArticle(int id);
    // 修改：用新文件内容替换 id 号文章的词频表
    bool updateArticle(int id,const string& path,string& err);

    int size()const{ return (int)arts.size(); }
    const vector<Article>& articles()const{ return arts; }
    const HashTable& dfTable()const{ return df; }
    int indexOf(int id)const;          // id -> 下标，没有返回 -1
    void clear();

    private:
    void dfAdd(const Document& d);     // 文章加入：它的每个不同单词 DF+1
    void dfRemove(const Document& d);  // 文章移除：它的每个不同单词 DF-1
    vector<Article> arts;
    HashTable df;
    int nextId=1;
};

#endif
