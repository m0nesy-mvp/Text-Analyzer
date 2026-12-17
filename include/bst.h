#ifndef BST_H
#define BST_H

// 数据结构：二叉排序树（Data Structures）
#include "text_processing.h"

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

#endif
