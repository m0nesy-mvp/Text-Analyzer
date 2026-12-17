#ifndef MERGE_SORT_H
#define MERGE_SORT_H

// 算法：稳定归并排序，按频次降序（同频保持原来的字母序）
#include "text_processing.h"

bool before(const StringCount& a, const StringCount& b);
void merge(vector<StringCount>& v, int l, int mid, int r);
void mergeSort(vector<StringCount>& v, int l, int r);

#endif
