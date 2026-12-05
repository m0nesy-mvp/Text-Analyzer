#include<iostream>
#include<fstream>
#include<string>
#include<cctype>
#include <windows.h>
using namespace std;

struct StringCount{
    string str; //单词
    int num=0;    //次数
};
class BiSortTree
{
    private:
    struct BiNode{
        StringCount data;
        BiNode *lchild=nullptr;
        BiNode *rchild=nullptr;
    };
    public:
    BiSortTree()
    {
        root=nullptr;
    }
    ~BiSortTree()
    {
        Release(root);
    }
    void InsertBST(const string& x)
    {
        root=InsertBST(root,x);
    }
    BiSortTree(const BiSortTree&) = delete;
    BiSortTree& operator=(const BiSortTree&) = delete;
    int SearchBST(const string& k)const
    {
        return SearchBST(root,k);
    }
    int sizeBST()const
    {
        return sizeBST(root);
    }
    int heightBST()const
    {
        return heightBST(root);
    }
    void printInOrder()const
    {
        printInOrder(root);
    }
    private:
    BiNode *InsertBST(BiNode*bt,const string& x);
    int SearchBST(const BiNode*bt,const string& k)const;
    void Release(BiNode*bt);
    int heightBST(const BiNode*bt)const;
    int sizeBST(const BiNode*bt)const;
    void printInOrder(const BiNode* bt)const;
    BiNode*root;
  
};
BiSortTree::BiNode* BiSortTree::InsertBST(BiNode *bt,const string&x)
{
    if(bt==nullptr)
    {
        BiNode* s=new BiNode;
        s->data.str=x;
        s->data.num=1;
        bt=s;
        return bt;
    }
    else if(bt->data.str>x)
    {
        bt->lchild=InsertBST(bt->lchild,x);
    }
    else if(bt->data.str<x)
    {
        bt->rchild=InsertBST(bt->rchild,x);
    }
    else
    {
        bt->data.num++;
    }
    return bt;
}

void BiSortTree::Release(BiNode* bt)
{
    if(bt==nullptr)
    {
        return;
    }
    else{
    Release(bt->lchild);
    Release(bt->rchild);
    delete bt;
    }
}

void BiSortTree::printInOrder(const BiNode* bt)const
{
    if(bt==nullptr)
    {
        return;
    }
    else{
        printInOrder(bt->lchild);
        cout<<bt->data.str<<" "<<bt->data.num<<endl;
        printInOrder(bt->rchild);
    }
}

int BiSortTree::SearchBST(const BiNode*bt,const string& k)const
{
    if(bt==nullptr)
    {
        return 0;
    }
    else
    {
    if(bt->data.str>k)
    {
       return SearchBST(bt->lchild,k);
    }
    else if(bt->data.str<k)
    {
       return SearchBST(bt->rchild,k);
    }   
    else
    return bt->data.num;
    }
}

int BiSortTree::heightBST(const BiNode*bt)const
{
    if(bt==nullptr)
    {
        return 0;
    }
    else{
        int lh=heightBST(bt->lchild);
        int rh=heightBST(bt->rchild);
        return (lh>rh)?(lh+1):(rh+1);
    }
}

int BiSortTree::sizeBST(const BiNode*bt)const
{
    if(bt==nullptr)
    {
        return 0;
    }
    else{
        int lz=sizeBST(bt->lchild);
        int rz=sizeBST(bt->rchild);
        return lz+rz+1;
    }
}


int main()
{
    SetConsoleOutputCP(CP_UTF8); //防止中文输出乱码
    BiSortTree tree;
    ifstream in("data/sorted.txt");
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
            tree.InsertBST(w);
            w.clear();
        }


    }
    if(!w.empty())
    {
        tree.InsertBST(w);
        w.clear();
    }

    tree.printInOrder();
    cout<<"不同单词数："<<tree.sizeBST()<<endl;
    cout<<"树高: "<<tree.heightBST()<<endl;
    
    string a;
    cout<<"请输入要查找的对象："<<endl;
    cin>>a;
    cout<<tree.SearchBST(a)<<endl;
    return 0;
}
