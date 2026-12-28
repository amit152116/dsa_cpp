// Most valuable load for a knapsack when items can be split.
// Idea: greedy, take the highest value per weight first.
// Time: O(n log n), space: O(n)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

struct Item {
    int weight;
    int value;
};

// Items can be split. Takes the highest value per weight first.
auto fractional_knapsack(vector<Item> items, int max_weight) -> double {
    sort(items.begin(), items.end(), [](const Item& a, const Item& b) {
        // a.value / a.weight > b.value / b.weight, without rounding
        return static_cast<long long>(a.value) * b.weight >
               static_cast<long long>(b.value) * a.weight;
    });
    double total = 0;
    for (const auto& [weight, value] : items) {
        if (max_weight >= weight) {
            max_weight -= weight;
            total += value;
        } else {
            total += static_cast<double>(value) * max_weight / weight;
            break;
        }
    }
    return total;
}

// Fills the knapsack in every possible order of the items
auto brute_force(const vector<Item>& items, int max_weight) -> double {
    vector<int> order(items.size());
    iota(order.begin(), order.end(), 0);
    double best = 0;
    do {
        double total = 0;
        int room = max_weight;
        for (int i : order) {
            int taken = min(room, items[i].weight);
            total +=
                static_cast<double>(items[i].value) * taken / items[i].weight;
            room -= taken;
        }
        best = max(best, total);
    } while (next_permutation(order.begin(), order.end()));
    return best;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        vector<Item> items(generator() % 6);
        for (auto& [weight, value] : items) {
            weight = 1 + generator() % 10;
            value = generator() % 30;
        }
        int max_weight = generator() % 30;
        double actual = fractional_knapsack(items, max_weight);
        double expected = brute_force(items, max_weight);
        // Rounding differs, so compare with a tolerance
        check_equal(
            abs(actual - expected) < 1e-9, true,
            fmt::format("knapsack {}: {} instead of {}", i, actual, expected));
    }
}

void demo() {
    // {Weight,Value}
    vector<Item> items = {
        {7, 21},
        {4, 24},
        {6, 12},
        {5, 40},
        {6, 30}
    };
    print(fractional_knapsack(items, 20));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
