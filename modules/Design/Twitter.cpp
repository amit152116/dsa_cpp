// Small Twitter: post, follow, unfollow and read the newest tweets.
// Idea: all tweets are in one list in the order of posting. The feed walks it
// backwards and takes the tweets of the user and of everyone they follow.
// Time: O(t) per feed for t tweets, space: O(t)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <memory>
#include <random>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
using namespace std;

class Twitter {
  private:

    struct Tweet {
        int tweet_id;
        string msg;

        Tweet(int id, string msg) : tweet_id(id), msg(std::move(msg)) {}

        void print() const { ::print(tweet_id, "->", msg); }
    };

    unordered_map<int, unordered_set<int>> users_;
    vector<pair<int, unique_ptr<Tweet>>> tweets_;

  public:

    Twitter() = default;

    void post_tweet(int user_id, int tweet_id, string msg) {
        tweets_.emplace_back(user_id,
                             make_unique<Tweet>(tweet_id, std::move(msg)));
    }

    void follow(int user_id, int followee_id) {
        users_[user_id].insert(followee_id);
    }

    void unfollow(int user_id, int followee_id) {
        users_[user_id].erase(followee_id);
    }

    // Newest first. The returned pointers stay owned by this object
    auto get_tweets(int user_id, size_t size = 10) -> vector<Tweet*> {
        vector<Tweet*> arr;
        auto following = users_[user_id];
        for (int i = static_cast<int>(tweets_.size()) - 1; i >= 0; i--) {
            if (arr.size() == size) { break; }
            auto user = tweets_[i].first;
            auto* tweet = tweets_[i].second.get();
            if (user == user_id || following.find(user) != following.end()) {
                arr.push_back(tweet);
            }
        }
        return arr;
    }
};

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 200; i++) {
        Twitter twitter;
        vector<pair<int, int>> tweets;  // {user, tweet id}
        set<pair<int, int>> follows;
        for (int id = 0; id < 60; id++) {
            int user = generator() % 4;
            int other = generator() % 4;
            switch (generator() % 4) {
                case 0:
                    twitter.follow(user, other);
                    follows.emplace(user, other);
                    break;
                case 1:
                    twitter.unfollow(user, other);
                    follows.erase({user, other});
                    break;
                default:
                    twitter.post_tweet(user, id, "hello");
                    tweets.emplace_back(user, id);
            }

            size_t size = generator() % 6;
            vector<int> expected;
            for (auto it = tweets.rbegin(); it != tweets.rend(); ++it) {
                bool visible =
                    it->first == user || follows.contains({user, it->first});
                if (visible && expected.size() < size) {
                    expected.push_back(it->second);
                }
            }
            vector<int> actual;
            for (auto* tweet : twitter.get_tweets(user, size)) {
                actual.push_back(tweet->tweet_id);
            }
            check_equal(actual, expected,
                        fmt::format("feed of {}, size {}", user, size));
        }
    }
}

void demo() {
    Twitter twitter;
    twitter.post_tweet(1, 1, "hello");
    auto tweets = twitter.get_tweets(1);
    twitter.post_tweet(2, 2, "hello");
    twitter.post_tweet(3, 3, "hello");
    twitter.post_tweet(1, 4, "how are you");
    twitter.post_tweet(2, 5, "i am fine");
    twitter.post_tweet(4, 6, "hello");

    twitter.follow(1, 2);
    tweets = twitter.get_tweets(1);
    for (auto* it : tweets) {
        it->print();
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
