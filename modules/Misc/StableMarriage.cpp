#include <fmt/format.h>

#include <queue>
#include <unordered_map>
#include <vector>

/*----------------------------------------------------------------------*/
/*-------------------  Gale Shapely Algorithm  -------------------------*/
/*----------------------------------------------------------------------*/

static void stable_marriage(std::vector<std::vector<int>> men_preferences,
                            std::vector<std::vector<int>> women_preferences) {
    std::unordered_map<int, int> mens_pairing;
    std::unordered_map<int, int> womens_pairing;

    std::queue<int> free_men;

    for (size_t i = 0; i < men_preferences.size(); i++) {
        free_men.push(i + 1);
    }

    // Track where each man is in his proposal list
    std::vector<size_t> next_proposal(men_preferences.size(), 0);

    while (!free_men.empty()) {
        auto curr_man = free_men.front();
        free_men.pop();

        // Get his next preferred woman
        int woman =
            men_preferences[curr_man - 1][next_proposal[curr_man - 1]++];

        auto woman_pair = womens_pairing.find(woman);
        if (woman_pair == womens_pairing.end()) {
            // Woman is Free
            mens_pairing[curr_man] = woman;
            womens_pairing[woman] = curr_man;
        } else {
            // Woman is already paired
            auto engaged_man = woman_pair->second;
            bool is_stable = true;
            for (auto man : women_preferences[woman - 1]) {
                if (man == curr_man) {
                    is_stable = false;
                    break;
                }
                if (man == engaged_man) { break; }
            }
            if (!is_stable) {
                // She prefers new man → break engagement
                womens_pairing[woman] = curr_man;
                mens_pairing[curr_man] = woman;

                // Old fiancé becomes free again
                mens_pairing.erase(engaged_man);
                free_men.push(engaged_man);
            } else {
                free_men.push(curr_man);
            }
        }
    }

    fmt::print("\nStable Marriage Pairing: \n");
    for (auto it : mens_pairing) {
        fmt::print("M{}: W{}\n", it.first, it.second);
    }

    fmt::print("\nStable Marriage Pairing: \n");
    for (auto it : womens_pairing) {
        fmt::print("W{}: M{}\n", it.first, it.second);
    }
}

auto main(int /*argc*/, char* /*argv*/[]) -> int {
    // Men’s preferences: men[man][rank] = woman
    std::vector<std::vector<int>> men_preferences = {
        {2, 1, 3, 4}, // M1
        {1, 3, 4, 2}, // M2
        {3, 2, 1, 4}, // M3
        {1, 2, 4, 3}  // M4
    };

    // Women’s preferences: women[woman][rank] = man
    std::vector<std::vector<int>> women_preferences = {
        {3, 1, 2, 4}, // W1
        {4, 3, 2, 1}, // W2
        {4, 3, 1, 2}, // W3
        {2, 4, 1, 3}  // W4
    };

    // Just print them to verify
    fmt::print("Men's Preferences\n");
    for (size_t i = 0; i < men_preferences.size(); ++i) {
        fmt::print("M{}: ", i + 1);
        for (int w : men_preferences[i]) {
            fmt::print("W{} ", w);
        }
        fmt::print("\n");
    }

    fmt::print("Women's Preferences\n");
    for (size_t i = 0; i < women_preferences.size(); ++i) {
        fmt::print("W{}: ", i + 1);
        for (int m : women_preferences[i]) {
            fmt::print("M{} ", m);
        }
        fmt::print("\n");
    }

    stable_marriage(men_preferences, women_preferences);
    return 0;
}
