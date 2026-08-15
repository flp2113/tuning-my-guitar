#pragma once

#include <vector>
#include <cmath>
#include <algorithm>

class Yin {
public:
    Yin(int buffer_size, double sample_rate, double threshold = 0.15) 
    : buffer_size(buffer_size), sample_rate(sample_rate), threshold(threshold){

        half_buffer_size = buffer_size / 2;
        yin_buffer.resize(half_buffer_size, 0.0f);
    }
    
    float get_pitch(const float* buffer) {
        squared_difference(buffer);
        cumulative_mean_normalized_difference();
        int tau_estimate = absolute_threshold();

        if (tau_estimate != -1) {
            float better_tau = parabolic_interpolation(tau_estimate);
            return sample_rate / better_tau;
        }

        return -1.0f;
    }

private:
    int buffer_size;
    int half_buffer_size;
    double sample_rate;
    double threshold;
    std::vector<float> yin_buffer;

    void squared_difference(const float* buffer) {
        for (int tau = 0; tau < half_buffer_size; tau++) {
            yin_buffer[tau] = 0.0f;
            for (int i = 0; i < half_buffer_size; i++) {
                float delta = buffer[i] - buffer[i + tau];
                yin_buffer[tau] += delta * delta;
            }
        }
    }

    void cumulative_mean_normalized_difference() {
        yin_buffer[0] = 1.0f;
        float running_sum = 0.0f;
        for (int tau = 1; tau < half_buffer_size; tau++) {
            running_sum += yin_buffer[tau];
            yin_buffer[tau] *= tau / running_sum;
        }
    }

    int absolute_threshold() {
        for (int tau = 2; tau < half_buffer_size; tau++) {
            if (yin_buffer[tau] < threshold) {
                while(tau + 1< half_buffer_size && yin_buffer[tau + 1] < yin_buffer[tau]) {
                    tau++;
                }
                return tau;
            }
        }

        auto min_it = std::min_element(yin_buffer.begin() + 2, yin_buffer.end());
        return std::distance(yin_buffer.begin(), min_it);
    }

    float parabolic_interpolation(int tau_estimate) {
        if (tau_estimate < 1 || tau_estimate >= half_buffer_size - 1) {
            return static_cast<float>(tau_estimate);
        }

        int x0 = tau_estimate - 1;
        int x2 = tau_estimate + 1;

        float s0 = yin_buffer[x0];
        float s1 = yin_buffer[tau_estimate];
        float s2 = yin_buffer[x2];

        float denominator = 2.0f * (s2 - 2.0f * s1 + s0);
        if (denominator == 0.0f) {
            return static_cast<float>(tau_estimate);
        }

        return tau_estimate - (s2 - s0) / denominator;
    }

};
