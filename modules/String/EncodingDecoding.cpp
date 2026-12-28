#include <bits/stdc++.h>

using namespace std;

/*
    URL Shortener
    Each new URL gets the next counter value, written in base 62.
    The same long URL always maps to the same short URL.
*/
class URLShortner {
  private:

    string prefix_ = "http://tiny.url/";
    vector<string> urls_;                // id -> long url
    unordered_map<string, size_t> ids_;  // long url -> id

    static auto to_base62(size_t num) -> string {
        const string digits =
            "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
        string code;
        do {
            code += digits[num % 62];
            num /= 62;
        } while (num > 0);
        reverse(code.begin(), code.end());
        return code;
    }

    unordered_map<string, size_t> codes_;  // short code -> id

  public:

    auto encoding(const string& long_url) -> string {
        auto [it, inserted] = ids_.try_emplace(long_url, urls_.size());
        string code = to_base62(it->second);
        if (inserted) {
            urls_.push_back(long_url);
            codes_[code] = it->second;
        }
        return prefix_ + code;
    }

    // Returns an empty string if the short URL is unknown
    auto decoding(const string& short_url) -> string {
        if (short_url.compare(0, prefix_.length(), prefix_) != 0) { return ""; }
        auto it = codes_.find(short_url.substr(prefix_.length()));
        return it == codes_.end() ? "" : urls_[it->second];
    }
};

auto main() -> int {
    URLShortner shortner;
    string short_url = shortner.encoding("https://example.com/some/long/path");
    cout << short_url << '\n';
    cout << shortner.decoding(short_url) << '\n';
    return 0;
}
