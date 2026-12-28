#include <iostream>
#include <memory>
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

        void print() const { cout << tweet_id << " -> " << msg << '\n'; }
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

    // The returned pointers stay owned by this object
    auto get_tweets(int user_id, int size = 10) -> vector<Tweet*> {
        vector<Tweet*> arr;
        auto following = users_[user_id];
        for (int i = static_cast<int>(tweets_.size()) - 1; i >= 0; i--) {
            auto user = tweets_[i].first;
            auto* tweet = tweets_[i].second.get();
            if (user == user_id || following.find(user) != following.end()) {
                arr.push_back(tweet);
                size--;
                if (size == 0) { break; }
            }
        }
        return arr;
    }
};

auto main() -> int {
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
    return 0;
}
