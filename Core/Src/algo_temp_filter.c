#include "algo_temp_filter.h"

static float algo_temp_filter_normalize_alpha(float alpha)
{
    if (alpha <= 0.0f) {
        return 1.0f;
    }

    if (alpha > 1.0f) {
        return 1.0f;
    }

    return alpha;
}

void AlgoTempFilter_Init(AlgoTempFilter *filter, float alpha)
{
    if (filter == 0) {
        return;
    }

    filter->alpha = algo_temp_filter_normalize_alpha(alpha);
    filter->value_c = 0.0f;
    filter->valid = false;
}

void AlgoTempFilter_Reset(AlgoTempFilter *filter)
{
    if (filter == 0) {
        return;
    }

    filter->value_c = 0.0f;
    filter->valid = false;
}

bool AlgoTempFilter_Update(AlgoTempFilter *filter, float sample_c, float *filtered_c)
{
    if (filter == 0) {
        return false;
    }

    if (!filter->valid) {
        filter->value_c = sample_c;
        filter->valid = true;
    } else {
        filter->value_c += (sample_c - filter->value_c) * filter->alpha;
    }

    if (filtered_c != 0) {
        *filtered_c = filter->value_c;
    }

    return filter->valid;
}
