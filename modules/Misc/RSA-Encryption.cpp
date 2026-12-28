#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
using namespace std;

class RsaKey {
  private:

    int public_key_, private_key_;
    int phi_{};
    int n_{};
    void prime_sieve(int n);

  public:

    explicit RsaKey(int n) {
        prime_sieve(n);
        vector<int> e;
        vector<int> d;
        vector<int> gcd(phi_, 0);
        for (int i = 2; i < phi_; i++) {
            if (gcd[i] == 0) {
                int divisor1 = __gcd(i, n_);
                int divisor2 = __gcd(i, phi_);
                if (divisor2 != 1 || divisor1 != 1) { gcd[i] = 1; }
                for (int j = i * i; j < phi_; j += i) {
                    gcd[j] = 1;
                }
            }
        }
        for (int i = 2; i < phi_; i++) {
            if (gcd[i] == 0) { e.push_back(i); }
        }
        int size = e.size();
        for (int i = 0; i < size; i++) {
            int x = e[i];
            while (true) {
                int mod = (x * e[i]) % phi_;
                if (mod == 1 && x != e[i] && x != n_) { break; }
                x += 2;
            }
            d.push_back(x);
        }
        int sum = INT_MAX;
        for (int i = 0; i < size; i++) {
            int de = d[i] + e[i];
            if (de < sum) {
                sum = de;
                public_key_ = e[i];
                private_key_ = d[i];
            }
        }
    }

    ~RsaKey() = default;

    [[nodiscard]] auto get_n() const -> int { return n_; }

    [[nodiscard]] auto get_phi() const -> int { return phi_; }

    [[nodiscard]] auto get_public_key() const -> int { return public_key_; }

    [[nodiscard]] auto get_private_key() const -> int { return private_key_; }
};

void RsaKey::prime_sieve(int n) {
    vector<int> arr(n, 0);
    for (int i = 2; i < n; i++) {
        if (arr[i] == 0) {
            for (int j = i * i; j < n; j += i) {
                arr[j] = 1;
            }
        }
    }
    vector<int> primes;
    int j = 0;
    for (int i = n - 1; i > 1; i--) {
        if (arr[i] == 0) {
            primes.push_back(i);
            j++;
        }
        if (j == 2) { break; }
    }
    n_ = primes[0] * primes[1];
    phi_ = (primes[0] - 1) * (primes[1] - 1);
}

auto main() -> int {
    FAST;
    RsaKey key(6);
    cout << key.get_n() << '\n';
    cout << key.get_private_key() << '\n';
    cout << key.get_public_key() << '\n';

    int text = 2;
    int cipher = pow(text, key.get_public_key());
    cipher = cipher % key.get_n();
    cout << cipher << '\n';

    return 0;
}