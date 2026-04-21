#ifndef ALGO_TEMP_FILTER_H
#define ALGO_TEMP_FILTER_H

#include <stdbool.h>

typedef struct {
    float alpha;
    float value_c;
    bool valid;
} AlgoTempFilter;

void AlgoTempFilter_Init(AlgoTempFilter *filter, float alpha);
void AlgoTempFilter_Reset(AlgoTempFilter *filter);
bool AlgoTempFilter_Update(AlgoTempFilter *filter, float sample_c, float *filtered_c);

#endif
