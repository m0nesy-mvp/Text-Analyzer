#include<iostream>
#include<fstream>
#include<string>
#include<cctype>
#include <windows.h>
#include <vector>
#include <iomanip>
#include<cmath>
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


class AVLTree
{
    private:
    struct BiNode{
        StringCount data;
        BiNode *lchild=nullptr;
        BiNode *rchild=nullptr;
        int height=1;
    };
    public:
    AVLTree()
    {
        root=nullptr;
    }
    ~AVLTree()
    {
        Release(root);
    }
    void InsertAVL(const string& x)
    {
        root=InsertAVL(root,x);
    }
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;
    int SearchAVL(const string& k)const
    {
        return SearchAVL(root,k);
    }
    int sizeAVL()const
    {
        return sizeAVL(root);
    }
    int heightAVL()const
    {
        return heightAVL(root);
    }
    void printInOrder()const
    {
        printInOrder(root);
    }
    void collectInOrder(vector<StringCount>& out)const
    {
        collectInOrder(root,out);
    }
    private:
    BiNode *InsertAVL(BiNode*bt,const string& x);
    int SearchAVL(const BiNode*bt,const string& k)const;
    void Release(BiNode*bt);
    int heightAVL(const BiNode*bt)const;
    int sizeAVL(const BiNode*bt)const;
    void printInOrder(const BiNode* bt)const;
    void collectInOrder(const BiNode* bt,vector<StringCount>& out)const;
    BiNode* adjustAVL(BiNode* bt);
    int getHeight(const BiNode* p)const;
    int getBF(BiNode* bt);
    BiNode* rotateRight(BiNode* bt);
    BiNode* rotateLeft(BiNode* bt);
    BiNode*root;
  
};
AVLTree::BiNode* AVLTree::InsertAVL(BiNode *bt,const string&x)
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
        bt->lchild=InsertAVL(bt->lchild,x);
    }
    else if(bt->data.str<x)
    {
        bt->rchild=InsertAVL(bt->rchild,x);
    }
    else
    {
        bt->data.num++;
    }   
    return adjustAVL(bt);
}

int AVLTree::getHeight(const BiNode* p)const
{
    if(p==nullptr)
    {
        return 0;
    }
    return p->height;
}

AVLTree::BiNode* AVLTree::adjustAVL(BiNode* bt)
{
    int lheight=getHeight(bt->lchild);
    int rheight=getHeight(bt->rchild);
    bt->height=lheight>rheight?lheight+1:rheight+1;
    if(getBF(bt)>1)
    {
        if(getBF(bt->lchild)>=0)
        {
           return rotateRight(bt);
        }
        else if(getBF(bt->lchild)<0)
        {
            bt->lchild=rotateLeft(bt->lchild);
            return rotateRight(bt);
        }
    }
    else if(getBF(bt)<-1)
    {
        if(getBF(bt->rchild)>0)
        {
            bt->rchild=rotateRight(bt->rchild);
            return rotateLeft(bt);
        }
        else if(getBF(bt->rchild)<=0)
        {
            return rotateLeft(bt);
        }
    }
    return bt;
}

AVLTree::BiNode* AVLTree::rotateRight(BiNode* bt)
{
     BiNode* temp=bt->lchild;
           bt->lchild=temp->rchild;
           temp->rchild=bt;
           int lheight=getHeight(bt->lchild);
           int rheight=getHeight(bt->rchild);
           bt->height=lheight>rheight?lheight+1:rheight+1;
           int tlheight=getHeight(temp->lchild);
           int trheight=getHeight(temp->rchild);
           temp->height=tlheight>trheight?tlheight+1:trheight+1;
           return temp;
}

AVLTree::BiNode* AVLTree::rotateLeft(BiNode* bt)
{
    BiNode* temp=bt->rchild;
    bt->rchild=temp->lchild;
    temp->lchild=bt;
    int lheight=getHeight(bt->lchild);
    int rheight=getHeight(bt->rchild);
    bt->height=lheight>rheight?lheight+1:rheight+1;
    int tlheight=getHeight(temp->lchild);
    int trheight=getHeight(temp->rchild);
    temp->height=tlheight>trheight?tlheight+1:trheight+1;
    return temp;

}
int AVLTree::getBF(BiNode* bt)
{
    return getHeight(bt->lchild)-getHeight(bt->rchild);
}


void AVLTree::Release(BiNode* bt)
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

void AVLTree::collectInOrder(const BiNode* bt,vector<StringCount>& out)const
{
     if(bt==nullptr)
    {
        return;
    }
    collectInOrder(bt->lchild,out);
    out.push_back(bt->data);
    collectInOrder(bt->rchild,out);
}
bool before(const StringCount& a, const StringCount& b)
{
    return a.num>b.num;
}
void merge(vector<StringCount>& v, int l, int mid, int r)
{
    vector<StringCount> tmp;
    int i=l;
    int j=mid+1;
    while(i<=mid&&j<=r)
    {
        if(before(v[j],v[i]))
        {
            tmp.push_back(v[j]);
            j++;
        }
        else{
            tmp.push_back(v[i]);
            i++;
        }
    }

    while(i<=mid)
    {
        tmp.push_back(v[i]);
        i++;
    }

    while(j<=r)
    {
        tmp.push_back(v[j]);
        j++;
    }

    for(size_t k=0;k<tmp.size();k++)
    {
        v[l+k]=tmp[k];
    }
}
void mergeSort(vector<StringCount>& v, int l, int r)
{
        if(l>=r)
        {
            return;
        }
        int mid=(l+r)/2;
        mergeSort(v,l,mid);
        mergeSort(v,mid+1,r);
        merge(v,l,mid,r);
}
void AVLTree::printInOrder(const BiNode* bt)const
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

int AVLTree::SearchAVL(const BiNode*bt,const string& k)const
{
    if(bt==nullptr)
    {
        return 0;
    }
    else
    {
    if(bt->data.str>k)
    {
       return SearchAVL(bt->lchild,k);
    }
    else if(bt->data.str<k)
    {
       return SearchAVL(bt->rchild,k);
    }   
    else
    return bt->data.num;
    }
}

int AVLTree::heightAVL(const BiNode*bt)const
{
    if(bt==nullptr)
    {
        return 0;
    }
    else{
        int lh=heightAVL(bt->lchild);
        int rh=heightAVL(bt->rchild);
        return (lh>rh)?(lh+1):(rh+1);
    }
}

int AVLTree::sizeAVL(const BiNode*bt)const
{
    if(bt==nullptr)
    {
        return 0;
    }
    else{
        int lz=sizeAVL(bt->lchild);
        int rz=sizeAVL(bt->rchild);
        return lz+rz+1;
    }
}

double cosineMerge(const vector<StringCount>& A,const vector<StringCount>& B)
{
    size_t i=0,j=0;
    double sumA=0,sumB=0;
    double dot=0;
    if(A.size()==0||B.size()==0)
    {
        cout<<"有文件为空"<<endl;
        return 0;
    }
    while(i<A.size()&&j<B.size())
    {
        if(A[i].str==B[j].str)
        {
            double tmp=(double)A[i].num*B[j].num;
            dot+=tmp;
            i++;
            j++;
        }
        else if(A[i].str<B[j].str)
        {
            i++;
        }
        else
            j++;    
    }
    i=0;
    j=0;
    while(i<A.size())
    {
        sumA+=(double)A[i].num*A[i].num;
        i++;
    }
    while(j<B.size())
    {
        sumB+=(double)B[j].num*B[j].num;
        j++;
    }
    double sim=dot/(sqrt(sumA)*sqrt(sumB));
    return sim;
}




int main()
{
    SetConsoleOutputCP(CP_UTF8); //防止中文输出乱码
    BiSortTree tree;
    AVLTree tree2;

    AVLTree A;
    AVLTree B;
    // 第一个文件：展示 BST 和 AVL 的区别（词频、Top N 也用它）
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
            tree2.InsertAVL(w);
            w.clear();
        }


    }
    if(!w.empty())
    {
        tree.InsertBST(w);
        tree2.InsertAVL(w);
        w.clear();
    }

    // 第二个文件：同样的分词方法，单词只插进 A
    ifstream inA("data/test1.txt");
    if(!inA.is_open()){
        cerr<<"打不开文件"<<endl;
        return 1;
    }
    while(inA.get(c))
    {
        if(isalpha((unsigned char)c))
        {
            char low=tolower((unsigned char)c);
            w+=low;
        }
        else if(!w.empty())
        {
            A.InsertAVL(w);
            w.clear();
        }
    }
    if(!w.empty())
    {
        A.InsertAVL(w);
        w.clear();
    }

    // 第三个文件：同样的分词方法，单词只插进 B
    ifstream in2("data/test2.txt");
    if(!in2.is_open()){
        cerr<<"打不开文件"<<endl;
        return 1;
    }
    while(in2.get(c))
    {
        if(isalpha((unsigned char)c))
        {
            char low=tolower((unsigned char)c);
            w+=low;
        }
        else if(!w.empty())
        {
            B.InsertAVL(w);
            w.clear();
        }
    }
    if(!w.empty())
    {
        B.InsertAVL(w);
        w.clear();
    }


    vector<StringCount> wordA;
    A.collectInOrder(wordA);
    vector<StringCount> wordB;
    B.collectInOrder(wordB);
    cout<<"A和B的相似度是: "<<fixed << setprecision(4)<<cosineMerge(wordA,wordB)<<endl;

    vector<StringCount> words;
    tree2.collectInOrder(words);
    vector<StringCount>sorted=words;
    mergeSort(sorted,0,(int)sorted.size()-1);

    
    int total=0;
    cout<<"===== 全部词频（字母序）====="<<endl;
    for(size_t k=0;k<words.size();k++)
    {
        cout<<left<<setw(15)<<words[k].str<<words[k].num<<endl;
        total+=words[k].num;
    }
    cout<<"总词数："<<total<<"  不同单词数："<<tree2.sizeAVL()<<endl<<endl;

    
    int n=0;
    cout<<"请输入 N:";
    cin>>n;
    if(n<=0)
    {
        cout<<"N 必须是正整数"<<endl;
    }
    else
    {
        if(n>(int)sorted.size())
        {
            n=(int)sorted.size();  
        }
        cout<<"===== 高频词 Top "<<n<<" ====="<<endl;
        for(int k=0;k<n;k++)
        {
            cout<<right<<setw(3)<<k+1<<". "<<left<<setw(15)<<sorted[k].str<<sorted[k].num<<endl;
        }
    }
    cout<<endl;
    cout<<"不同BST单词数:"<<tree.sizeBST()<<endl;
    cout<<"不同AVL单词数:"<<tree2.sizeAVL()<<endl;
    cout<<"AVL树高:"<<tree2.heightAVL()<<endl;
    cout<<"BST树高:"<<tree.heightBST()<<endl;
    
    string a;
    cout<<"请输入要查找的对象："<<endl;
    cin>>a;
    cout<<"AVL查找: "<<tree2.SearchAVL(a)<<endl;
    cout<<"BST查找: "<<tree.SearchBST(a)<<endl;
    return 0;
}
