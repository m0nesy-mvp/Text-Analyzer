#ifndef MERGE_SORT_H
#define MERGE_SORT_H

// 稳定归并排序：按次数从多到少，次数相同的保持字母序
#include "text_processing.h"

bool before(const StringCount& a, const StringCount& b);
void merge(vector<StringCount>& v, int l, int mid, int r);
void mergeSort(vector<StringCount>& v, int l, int r);

#endif
