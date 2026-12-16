#include <deque>
#include <stack>
#include <utility>
#include <vector>

struct KnapsackSolution {
    int max_value = 0;
    std::vector<int> selected_items;
};

namespace {

struct SearchState {
    int index;
    int current_weight;
    int current_value;
    std::vector<int> chosen;
};

} // namespace

// Recursive DFS
KnapsackSolution solve_dfs_recursive(
    const std::vector<int>& values,
    const std::vector<int>& weights,
    int capacity
) {
    const int n = static_cast<int>(values.size());
    KnapsackSolution best;
    std::vector<int> current_items;

    auto dfs = [&](auto& self, int idx, int curr_weight, int curr_value) -> void {
        if (idx == n) {
            if (curr_value > best.max_value) {
                best.max_value = curr_value;
                best.selected_items = current_items;
            }
            return;
        }

        if (curr_weight + weights[idx] <= capacity) {
            current_items.push_back(idx);
            self(self, idx + 1, curr_weight + weights[idx], curr_value + values[idx]);
            current_items.pop_back();
        }

        self(self, idx + 1, curr_weight, curr_value);
    };

    dfs(dfs, 0, 0, 0);
    return best;
}

// Iterative DFS
KnapsackSolution solve_dfs_iterative(
    const std::vector<int>& values,
    const std::vector<int>& weights,
    int capacity
) {
    const int n = static_cast<int>(values.size());
    KnapsackSolution best;

    std::stack<SearchState> stk;
    stk.push(SearchState{0, 0, 0, {}});

    while (!stk.empty()) {
        SearchState state = std::move(stk.top());
        stk.pop();

        if (state.index == n) {
            if (state.current_value > best.max_value) {
                best.max_value = state.current_value;
                best.selected_items = std::move(state.chosen);
            }
            continue;
        }

        stk.push(SearchState{
            state.index + 1,
            state.current_weight,
            state.current_value,
            state.chosen
        });

        if (state.current_weight + weights[state.index] <= capacity) {
            std::vector<int> next_chosen = state.chosen;
            next_chosen.push_back(state.index);
            stk.push(SearchState{
                state.index + 1,
                state.current_weight + weights[state.index],
                state.current_value + values[state.index],
                std::move(next_chosen)
            });
        }
    }

    return best;
}

// Iterative BFS
KnapsackSolution solve_bfs_iterative(
    const std::vector<int>& values,
    const std::vector<int>& weights,
    int capacity
) {
    const int n = static_cast<int>(values.size());
    KnapsackSolution best;

    std::deque<SearchState> q;
    q.push_back(SearchState{0, 0, 0, {}});

    while (!q.empty()) {
        SearchState state = std::move(q.front());
        q.pop_front();

        if (state.index == n) {
            if (state.current_value > best.max_value) {
                best.max_value = state.current_value;
                best.selected_items = std::move(state.chosen);
            }
            continue;
        }

        if (state.current_weight + weights[state.index] <= capacity) {
            std::vector<int> next_chosen = state.chosen;
            next_chosen.push_back(state.index);
            q.push_back(SearchState{
                state.index + 1,
                state.current_weight + weights[state.index],
                state.current_value + values[state.index],
                std::move(next_chosen)
            });
        }

        q.push_back(SearchState{
            state.index + 1,
            state.current_weight,
            state.current_value,
            state.chosen
        });
    }

    return best;
}
