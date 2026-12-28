// Gives books to students in order, so that the largest number of pages for one
// student is as small as possible.
// Idea: binary search on the answer. Check whether a limit is enough by filling
// one student after the other.
// Time: O(n log(sum)), space: O(1)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

// True if m students can take all books with at most max pages each
auto possible(const vector<int>& arr, int m, int max) -> bool {
    int students = 1;
    int cur_sum = 0;
    for (int pages : arr) {
        if (pages > max) { return false; }
        if (pages + cur_sum > max) {
            students++;
            cur_sum = pages;
            if (students > m) { return false; }
        } else {
            cur_sum += pages;
        }
    }
    return true;
}

auto allocate_books(const vector<int>& books, int students) -> int {
    int result = 0;
    int start = 0;
    int end = accumulate(books.begin(), books.end(), 0);
    while (start <= end) {
        int mid = start + (end - start) / 2;
        if (possible(books, students, mid)) {
            result = mid;
            end = mid - 1;
        } else {
            start = mid + 1;
        }
    }
    return result;
}

// Tries every number of books for the first student
auto brute_force(const vector<int>& books, int students) -> int {
    if (students == 1) { return accumulate(books.begin(), books.end(), 0); }
    int best = INT_MAX;
    int pages = 0;
    for (size_t i = 0; i <= books.size(); i++) {
        vector<int> rest(books.begin() + i, books.end());
        best = min(best, max(pages, brute_force(rest, students - 1)));
        if (i < books.size()) { pages += books[i]; }
    }
    return best;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 500; i++) {
        vector<int> books(generator() % 8);
        for (auto& pages : books) {
            pages = 1 + generator() % 50;
        }
        int students = 1 + generator() % 4;
        check_equal(allocate_books(books, students),
                    brute_force(books, students),
                    fmt::format("{} for {} students", books, students));
    }
}

void demo() {
    print("Max Pages one Student get :",
          allocate_books({12, 34, 67, 90, 39}, 3));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
