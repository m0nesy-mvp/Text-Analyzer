#ifndef RETRIEVAL_H
#define RETRIEVAL_H

// 模块：文本检索基础（Retrieval）——文档表示、词频统计、读文档库
#include "text_processing.h"

// 文档：名字（路径）、字母序的(单词,频次)表、总词数
struct Document{
    string name;
    vector<StringCount> counts;
    int total=0;
};

// 一批单词 -> 字母序词频表（复用 AVLTree）
void countWords(const vector<string>& words,vector<StringCount>& out);
// 读一个文件为 Document（name=路径）
bool loadDocument(const string& path,Document& doc);
// 从内存字符串构造 Document（测试、新增文章时用）
Document makeDoc(const string& name,const string& text);
// 读文档库：dir/index.txt 每行一个文件名（原第 8 步/拓展模块用的 12 篇小文档库）
bool loadCorpus(const string& dir,vector<Document>& docs);
// 判断两个路径是不是同一个文件（filesystem::equivalent）
bool sameFile(const string& a,const string& b);

#endif
