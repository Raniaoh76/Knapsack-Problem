#include "greedy.hpp"
#include <algorithm>
#include <numeric>

ResultFrac greedyFractional(const Instance& inst, Strategy s) {
    int n = inst.values.size();
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);

    auto ratio = [&](int i) {
        return inst.weights[i] == 0 ? 1e18
                                    : (double)inst.values[i] / inst.weights[i];
    };

    std::sort(order.begin(), order.end(), [&](int a, int b) {
        switch (s) {
            case Strategy::MaxValue:  return inst.values[a] > inst.values[b];
            case Strategy::MinWeight: return inst.weights[a] < inst.weights[b];
            default:                  return ratio(a) > ratio(b);
        }
    });

    ResultFrac r;
    r.fraction.assign(n, 0.0);
    double remaining = inst.W;

    for (int i : order) {
        if (remaining <= 0) break;
        double take = inst.weights[i] == 0
                          ? 1.0
                          : std::min(1.0, remaining / inst.weights[i]);
        r.fraction[i] = take;
        r.value += take * inst.values[i];
        remaining -= take * inst.weights[i];
    }
    return r;
}