#ifndef TEXT_PROCESSING_H
#define TEXT_PROCESSING_H

// 模块：文本预处理与单词提取（Text Processing）
#include <string>
#include <vector>
using namespace std;

struct StringCount{
    string str; //单词
    int num=0;    //次数
};

// 读文件并分词：连续英文字母为一个词，统一小写，其他字节都是分隔符。打不开返回 false。
bool readWords(const string& path, vector<string>& out);
// 对内存中的字符串分词，规则与 readWords 相同（测试和新增文章时用）
vector<string> splitWords(const string& text);

#endif
