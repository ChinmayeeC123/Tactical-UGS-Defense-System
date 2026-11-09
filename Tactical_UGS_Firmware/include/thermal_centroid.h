#ifndef THERMAL_CENTROID_H
#define THERMAL_CENTROID_H

#define ROWS 8
#define COLS 8

struct CentroidResult {
    float peak_temp;
    float ambient_temp;
    float delta_temp;
    float center_x;
    float center_y;
    bool  is_biological;
};

class ThermalEngine {
public:
    static CentroidResult analyzeGrid(const float matrix[ROWS][COLS]) {
        CentroidResult res;
        float sum_energy = 0.0f;
        float weighted_x = 0.0f;
        float weighted_y = 0.0f;
        res.peak_temp = -100.0f;

        for (int r = 0; r < ROWS; r++) {
            for (int c = 0; c < COLS; c++) {
                float temp = matrix[r][c];
                sum_energy += temp;

                if (temp > res.peak_temp) {
                    res.peak_temp = temp;
                }
                weighted_x += (float)c * temp;
                weighted_y += (float)r * temp;
            }
        }

        res.ambient_temp = sum_energy / (float)(ROWS * COLS);
        res.delta_temp = res.peak_temp - res.ambient_temp;
        res.center_x = (sum_energy > 0.0f) ? (weighted_x / sum_energy) : 3.5f;
        res.center_y = (sum_energy > 0.0f) ? (weighted_y / sum_energy) : 3.5f;

        // Gating verification condition
        res.is_biological = (res.peak_temp >= 32.0f && res.peak_temp <= 38.5f && res.delta_temp >= 2.0f);

        return res;
    }
};

#endif