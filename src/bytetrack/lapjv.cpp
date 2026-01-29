#include "lapjv.h"
#include <cmath>
#include <limits>
#include <algorithm>
#include <vector>

#define LARGE 1000000

double lapjv(
    const std::vector<std::vector<float>>& cost,
    std::vector<int>& rowsol,
    std::vector<int>& colsol,
    bool extend_cost,
    float cost_limit,
    bool return_cost) {
    
    std::vector<std::vector<float>> cost_c = cost;
    int n_rows = cost.size();
    int n_cols = cost[0].size();
    rowsol.resize(n_rows);
    colsol.resize(n_cols);

    int n = 0;
    if (n_rows == n_cols) {
        n = n_rows;
    } else {
        if (!extend_cost) {
            return -1;
        }
    }

    if (extend_cost || cost_limit < LARGE) {
        n = n_rows + n_cols;
        cost_c.resize(n);
        for (size_t i = 0; i < cost_c.size(); i++)
            cost_c[i].resize(n);

        if (cost_limit < LARGE) {
            for (size_t i = n_rows; i < n; i++) {
                for (size_t j = n_cols; j < n; j++) {
                    cost_c[i][j] = cost_limit / 2.0;
                }
            }
        } else {
            float cost_max = -1;
            for (size_t i = 0; i < n_rows; i++) {
                for (size_t j = 0; j < n_cols; j++) {
                    if (cost[i][j] > cost_max)
                        cost_max = cost[i][j];
                }
            }
            for (size_t i = n_rows; i < n; i++) {
                for (size_t j = n_cols; j < n; j++) {
                    cost_c[i][j] = cost_max + 1;
                }
            }
        }

        for (size_t i = n_rows; i < n; i++) {
            for (size_t j = 0; j < n_cols; j++) {
                cost_c[i][j] = cost_limit / 2.0;
            }
        }
        for (size_t i = 0; i < n_rows; i++) {
            for (size_t j = n_cols; j < n; j++) {
                cost_c[i][j] = cost_limit / 2.0;
            }
        }
    }

    std::vector<float> u(n, 0);
    std::vector<float> v(n, 0);
    std::vector<int> shortestPathCosts(n);
    std::vector<int> path(n);
    std::vector<bool> SR(n);
    std::vector<bool> SC(n);
    std::vector<int> remaining(n);

    for (int i = 0; i < n; i++) {
        rowsol[i] = -1;
        colsol[i] = -1;
        shortestPathCosts[i] = 0;
        path[i] = -1;
    }

    for (int curRow = 0; curRow < n; curRow++) {
        float minVal = cost_c[curRow][0] - v[0];
        int j1 = 0;
        for (int j = 1; j < n; j++) {
            float h = cost_c[curRow][j] - v[j];
            if (h < minVal) {
                minVal = h;
                j1 = j;
            }
        }
        u[curRow] = minVal;

        if (colsol[j1] == -1) {
            rowsol[curRow] = j1;
            colsol[j1] = curRow;
        } else {
            int i1 = colsol[j1];
            for (int j = 0; j < n; j++) {
                shortestPathCosts[j] = cost_c[i1][j] - v[j] - minVal;
                path[j] = i1;
                SR[j] = false;
                SC[j] = false;
            }

            float minVal = std::numeric_limits<float>::max();
            int j1_idx = -1;
            
            SR[curRow] = true;
            SC[j1] = true;
            int numRemaining = n;
            for (int it = 0; it < n; it++) {
                if (!SC[it]) {
                    remaining[--numRemaining] = it;
                }
            }

            while (colsol[j1] >= 0) {
                int i1_idx = colsol[j1];
                minVal = std::numeric_limits<float>::max();
                j1_idx = -1;

                for (int r = numRemaining; r < n; r++) {
                    int j = remaining[r];
                    float h = cost_c[i1_idx][j] - v[j];
                    if (h < shortestPathCosts[j]) {
                        path[j] = i1_idx;
                        shortestPathCosts[j] = h;
                    }

                    if (shortestPathCosts[j] < minVal) {
                        minVal = shortestPathCosts[j];
                        j1_idx = j;
                    }
                }

                if (j1_idx >= 0) {
                    SC[j1_idx] = true;
                    for (int r = numRemaining; r < n; r++) {
                        if (remaining[r] == j1_idx) {
                            std::swap(remaining[r], remaining[numRemaining]);
                            numRemaining++;
                            break;
                        }
                    }
                }
                j1 = j1_idx;
            }

            if (j1 >= 0) {
                int i1_idx = path[j1];
                while (i1_idx != curRow) {
                    int j2 = rowsol[i1_idx];
                    colsol[j1] = i1_idx;
                    rowsol[i1_idx] = j1;
                    j1 = j2;
                    i1_idx = path[j1];
                }
                colsol[j1] = curRow;
                rowsol[curRow] = j1;
            }
        }
    }

    if (return_cost) {
        double cost_sum = 0;
        for (int i = 0; i < n_rows; i++) {
            cost_sum += cost[i][rowsol[i]];
        }
        return cost_sum;
    }
    return 0;
}
