#include "avl.h"
#include <iostream>
#include <iomanip>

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
