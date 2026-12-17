#include "merge_sort.h"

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
