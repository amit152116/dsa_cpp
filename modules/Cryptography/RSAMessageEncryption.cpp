// RSA on text with string arithmetic, for learning only: every character is
// encrypted alone, so this is not secure.
// Idea: raise the code of each character to the public key modulo n. The
// private key turns it back.
// Time: O(L * key) for L characters, space: O(L)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

auto multiplication(string a, string b) -> string {
    int m = a.length();
    int n = b.length();
    int size = m + n;
    vector<int> result(size, 0);
    for (int i = m - 1; i >= 0; i--) {
        for (int j = n - 1; j >= 0; j--) {
            int x = (a[i] - '0') * (b[j] - '0');
            result[i + j + 1] += x;
            result[i + j] += result[i + j + 1] / 10;
            result[i + j + 1] %= 10;
        }
    }
    int i = 0;
    while (i < size && result[i] == 0) {
        i++;
    }
    string ans;
    for (; i < size; i++) {
        ans += result[i] + '0';
    }
    return ans.empty() ? "0" : ans;
}

class RSA {
  private:

    unsigned long int public_key_ = 7, private_key_ = 823;
    string p_ = "61", q_ = "97";
    unsigned long int n_;

    // Computes base^exponent % n_
    [[nodiscard]] auto power(unsigned long int base, unsigned long int exponent)
        const -> unsigned long int {
        unsigned long int result = 1;
        while (exponent--) {
            result =
                stoul(multiplication(to_string(result), to_string(base))) % n_;
        }
        return result;
    }

  public:

    RSA() : n_(stoul(multiplication(p_, q_))) {}

    [[nodiscard]] auto get_public_key() const { return public_key_; }

    [[nodiscard]] auto get_private_key() const { return private_key_; }

    // Returns one number for each character
    [[nodiscard]] auto encrypt_message(const string& message) const
        -> vector<unsigned long int> {
        vector<unsigned long int> cipher;
        for (unsigned char character : message) {
            cipher.push_back(power(character, public_key_));
        }
        return cipher;
    }

    [[nodiscard]] auto decrypt_message(
        const vector<unsigned long int>& cipher) const -> string {
        string message;
        for (auto number : cipher) {
            message += static_cast<char>(power(number, private_key_));
        }
        return message;
    }
};

void self_check() {
    RSA rsa;
    check_equal(rsa.encrypt_message("A"), vector<unsigned long int>{5831},
                "65^7 % 5917");
    string all;
    for (int i = 0; i < 256; i++) {
        all += static_cast<char>(i);
    }
    check_equal(rsa.decrypt_message(rsa.encrypt_message(all)) == all, true,
                "every character comes back");
}

void demo() {
    string message = "Amit Kumar";
    RSA rsa;
    print(rsa.get_public_key(), rsa.get_private_key());
    for (unsigned char character : message) {
        print(static_cast<int>(character));
    }
    print();

    auto cipher = rsa.encrypt_message(message);
    for (auto number : cipher) {
        print(number);
    }
    print("Decrypted :", rsa.decrypt_message(cipher));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
