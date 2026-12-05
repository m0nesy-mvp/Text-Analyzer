#include<iostream>
#include<fstream>
#include<string>
#include<cctype>
using namespace std;
int main()
{
    ifstream in("data/test1.txt");
    if(!in.is_open()){
        cerr<<"打不开文件"<<endl;
        return 1;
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
            cout<<w<<endl;
            w.clear();
        }
    }
    if(!w.empty())
    {
        cout<<w<<endl;
        w.clear();
    }
    return 0;
}
