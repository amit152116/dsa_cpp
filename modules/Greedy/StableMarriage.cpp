// Pairs men and women so that no two people would both rather be with each
// other than with their partners (Gale-Shapley).
// Idea: every free man proposes to the next woman on his list. She accepts if
// she is free or prefers him to her partner, who becomes free again.
// Time: O(n^2), space: O(n^2)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

// preferences[person][rank], people are counted from 1
using Preferences = vector<vector<int>>;

// Returns the woman of each man, counted from 1. Index 0 is unused.
auto stable_marriage(const Preferences& men_preferences,
                     const Preferences& women_preferences) -> vector<int> {
    int n = men_preferences.size();

    // rank[woman][man]: position of the man in her list
    vector<vector<int>> rank(n + 1, vector<int>(n + 1));
    for (int woman = 1; woman <= n; woman++) {
        for (int i = 0; i < n; i++) {
            rank[woman][women_preferences[woman - 1][i]] = i;
        }
    }

    vector<int> mens_pairing(n + 1);
    vector<int> womens_pairing(n + 1);  // 0 if she is free
    vector<int> next_proposal(n + 1);   // where each man is in his list
    queue<int> free_men;
    for (int man = 1; man <= n; man++) {
        free_men.push(man);
    }

    while (!free_men.empty()) {
        int man = free_men.front();
        free_men.pop();
        int woman = men_preferences[man - 1][next_proposal[man]++];
        int engaged_man = womens_pairing[woman];

        if (engaged_man != 0 && rank[woman][engaged_man] < rank[woman][man]) {
            free_men.push(man);  // she prefers the man she has
            continue;
        }
        // She is free or prefers the new man, so the old one becomes free
        if (engaged_man != 0) { free_men.push(engaged_man); }
        womens_pairing[woman] = man;
        mens_pairing[man] = woman;
    }
    return mens_pairing;
}

auto position(const vector<int>& preferences, int person) -> ptrdiff_t {
    return find(preferences.begin(), preferences.end(), person) -
           preferences.begin();
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 500; i++) {
        int n = generator() % 7;
        Preferences men(n, vector<int>(n));
        Preferences women = men;
        for (auto* preferences : {&men, &women}) {
            for (auto& list : *preferences) {
                iota(list.begin(), list.end(), 1);
                shuffle(list.begin(), list.end(), generator);
            }
        }
        auto name = fmt::format("men {}, women {}", men, women);

        auto pairing = stable_marriage(men, women);
        set<int> partners(pairing.begin() + 1, pairing.end());
        check_equal(partners.size(), n, "everyone has a partner: " + name);
        for (int man = 1; man <= n; man++) {
            for (int other = 1; other <= n; other++) {
                // Would this man and the woman of the other one both change?
                int woman = pairing[other];
                bool he = position(men[man - 1], woman) <
                          position(men[man - 1], pairing[man]);
                bool she = position(women[woman - 1], man) <
                           position(women[woman - 1], other);
                check_equal(he && she, false, "unstable: " + name);
            }
        }
    }
}

void print_preferences(const Preferences& preferences, char from, char to) {
    for (size_t i = 0; i < preferences.size(); i++) {
        printfmt("{}{}: ", from, i + 1);
        for (int person : preferences[i]) {
            printfmt("{}{} ", to, person);
        }
        print();
    }
}

void demo() {
    // Men's preferences: men[man][rank] = woman
    Preferences men_preferences = {
        {2, 1, 3, 4}, // M1
        {1, 3, 4, 2}, // M2
        {3, 2, 1, 4}, // M3
        {1, 2, 4, 3}  // M4
    };

    // Women's preferences: women[woman][rank] = man
    Preferences women_preferences = {
        {3, 1, 2, 4}, // W1
        {4, 3, 2, 1}, // W2
        {4, 3, 1, 2}, // W3
        {2, 4, 1, 3}  // W4
    };

    print("Men's Preferences");
    print_preferences(men_preferences, 'M', 'W');
    print("Women's Preferences");
    print_preferences(women_preferences, 'W', 'M');

    print("\nStable Marriage Pairing:");
    auto pairing = stable_marriage(men_preferences, women_preferences);
    for (size_t man = 1; man < pairing.size(); man++) {
        printfmt("M{}: W{}\n", man, pairing[man]);
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
