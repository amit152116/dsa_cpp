// RSA key generation from small primes, for learning only: such keys are not
// secure.
// Idea: public and private key are inverse modulo phi, so raising a message to
// one and then to the other gives the message back.
// Time: O(phi^2) for the keys, space: O(phi)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

class RsaKey {
  private:

    int public_key_{}, private_key_{};
    int phi_{};
    int n_{};
    void prime_sieve(int n);

  public:

    // Uses the two largest primes below n. n must be at least 6: smaller primes
    // have no valid key.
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

// Computes base^exponent % mod
auto power_mod(long long base, int exponent, int mod) -> int {
    long long result = 1;
    for (base %= mod; exponent > 0; exponent >>= 1) {
        if (exponent & 1) { result = result * base % mod; }
        base = base * base % mod;
    }
    return static_cast<int>(result);
}

void self_check() {
    for (int n = 6; n <= 40; n++) {
        RsaKey key(n);
        int e = key.get_public_key();
        int d = key.get_private_key();
        check_equal(e * d % key.get_phi(), 1, fmt::format("keys, n = {}", n));
        for (int text = 0; text < key.get_n(); text++) {
            int cipher = power_mod(text, e, key.get_n());
            check_equal(power_mod(cipher, d, key.get_n()), text,
                        fmt::format("decrypted text, n = {}", n));
        }
    }
}

void demo() {
    RsaKey key(6);
    print(key.get_n());
    print(key.get_private_key());
    print(key.get_public_key());
    print(power_mod(2, key.get_public_key(), key.get_n()));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
