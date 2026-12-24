#include "text_processing.h"
#include <fstream>
#include <cctype>


// 连续的英文字母是一个单词，统一转小写
// 用二进制打开：Windows 文本模式遇到字节 0x1A 会提前结束
bool readWords(const string& path, vector<string>& out)
{
    ifstream in(path,ios::binary);
    if(!in.is_open())
    {
        return false;
    }
    char c;
    string w;
    while(in.get(c))
    {
        if(isalpha((unsigned char)c))
        {
            char low=tolower((unsigned char)c);
            w+=low;
        }
        else if(!w.empty())
        {
            out.push_back(w);
            w.clear();
        }
    }
    if(!w.empty())   // 最后一个单词也要收进来
    {
        out.push_back(w);
    }
    return true;
}


vector<string> splitWords(const string& text)
{
    vector<string> out;
    string w;
    for(size_t i=0;i<=text.size();i++)
    {
        char c=(i<text.size())?text[i]:' ';
        if(isalpha((unsigned char)c))
        {
            w+=(char)tolower((unsigned char)c);
        }
        else if(!w.empty())
        {
            out.push_back(w);
            w.clear();
        }
    }
    return out;
}
