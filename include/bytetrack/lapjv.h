#pragma once

#include <vector>

double lapjv(
    const std::vector<std::vector<float>>& cost,
    std::vector<int>& rowsol,
    std::vector<int>& colsol,
    bool extend_cost = false,
    float cost_limit = 1e10,
    bool return_cost = true
);
