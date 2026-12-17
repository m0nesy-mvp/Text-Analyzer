#ifndef AVL_H
#define AVL_H

// 数据结构：AVL 平衡二叉搜索树（Data Structures）
#include "text_processing.h"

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

#endif
