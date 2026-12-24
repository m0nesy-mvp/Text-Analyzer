#ifndef TEXT_PROCESSING_H
#define TEXT_PROCESSING_H

// 分词
#include <string>
#include <vector>
using namespace std;

struct StringCount{
    string str; //单词
    int num=0;    //次数
};

// 读文件并分词，打不开返回 false
bool readWords(const string& path, vector<string>& out);
// 对字符串分词
vector<string> splitWords(const string& text);

#endif
