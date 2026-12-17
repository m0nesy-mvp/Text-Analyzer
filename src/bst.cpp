#include "bst.h"
#include <iostream>
#include <iomanip>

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
