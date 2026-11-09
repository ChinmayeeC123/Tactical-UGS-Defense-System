#ifndef DSP_KURTOSIS_H
#define DSP_KURTOSIS_H

#include <stddef.h>
#include <math.h>

class SeismicDSP {
public:
    static float computeKurtosis(const float* buffer, size_t length) {
        if (length < 4) return 0.0f;

        // Step 1: Calculate Mean
        float sum = 0.0f;
        for (size_t i = 0; i < length; i++) {
            sum += buffer[i];
        }
        float mean = sum / (float)length;

        // Step 2: Compute 2nd Moment (Variance) and 4th Central Moment
        float m2 = 0.0f;
        float m4 = 0.0f;
        for (size_t i = 0; i < length; i++) {
            float diff = buffer[i] - mean;
            float diff_sq = diff * diff;
            m2 += diff_sq;
            m4 += diff_sq * diff_sq;
        }

        m2 /= (float)length;
        m4 /= (float)length;

        // Guard against divide-by-zero on quiet rails
        if (m2 < 1e-6f) return 3.0f; 

        return m4 / (m2 * m2);
    }
};

#endif