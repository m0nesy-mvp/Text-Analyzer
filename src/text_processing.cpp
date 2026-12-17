#include "text_processing.h"
#include <fstream>
#include <cctype>

// ===================================================================
//  公共工具：分词
// ===================================================================

// 读文件并分词，规则和 main 里原来的 get 循环完全一样：
// 连续的英文字母组成一个单词，统一转小写，其它字符都当分隔符。
// 单词按出现顺序放进 out。打不开文件返回 false。
// 用二进制方式打开（ios::binary）：Windows 的文本模式会把 0x1A(Ctrl+Z) 当成文件结束，
// 后面的内容就读不到了；二进制方式按原始字节读，0x1A 只是一个普通的非字母分隔符。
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
    if(!w.empty())   // 文件末尾没有分隔符时，最后一个单词也要收进来
    {
        out.push_back(w);
    }
    return true;
}


// 用字符串直接构造单词表，方便写小测试（分词规则同 readWords）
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
