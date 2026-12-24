#ifndef RETRIEVAL_H
#define RETRIEVAL_H

// 文档的表示和读取
#include "text_processing.h"

// 一篇文档：路径、字母序词频表、总词数
struct Document{
    string name;
    vector<StringCount> counts;
    int total=0;
};

// 单词列表 -> 字母序词频表
void countWords(const vector<string>& words,vector<StringCount>& out);
bool loadDocument(const string& path,Document& doc);
// 用字符串构造文档
Document makeDoc(const string& name,const string& text);
// 读 dir/index.txt 里列出的所有文档
bool loadCorpus(const string& dir,vector<Document>& docs);
// 是不是同一个文件
bool sameFile(const string& a,const string& b);
// 检查 BST、AVL、哈希表的统计结果是否一致
bool checkConsistency(const vector<string>& words,int cap);

#endif
