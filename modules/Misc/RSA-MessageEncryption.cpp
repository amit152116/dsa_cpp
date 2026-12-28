#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
using namespace std;

class RSA {
  private:

    unsigned long int public_key_ = 7, private_key_ = 823;
    string p_ = "61", q_ = "97";
    int len_p_, len_q_;
    unsigned long int n_;
    unsigned long int phi_;
    static auto multiplication(string a, string b) -> string;

  public:

    RSA() : len_p_(p_.length()), len_q_(q_.length()) {
        n_ = stol(multiplication(p_, q_));
        string a = p_;
        string b = q_;
        a[len_p_ - 1] -= 1;
        b[len_q_ - 1] -= 1;
        phi_ = stol(multiplication(a, b));
        // unsigned long int k=5;
        // while(true){
        //     if(__gcd(k,phi)==1 &&__gcd(k,N)==1){
        //         public_key=k;
        //         break;
        //     }
        //     if(__gcd(k+2,phi)==1 &&__gcd(k+2,N)==1){
        //         public_key=k+2;
        //         break;
        //     }
        //     k+=6;
        // }
        // auto d=public_key;
        // while(true){
        //     auto mod=(d*public_key)%phi;
        //     if(mod==1 && d!=public_key){
        //         private_key=d;
        //         break;
        //     }
        //     d+=2;
        // }
        cout << public_key_ << ' ' << private_key_ << '\n';
    }

    [[nodiscard]] auto encrypt_message(string a) const -> string {
        int len = a.length();
        vector<string> arr(len);
        for (int i = 0; i < len; i++) {
            int obj = a[i];
            arr[i] = to_string(obj);
            cout << arr[i] << '\n';
        }
        cout << '\n';
        for (int i = 0; i < len; i++) {
            string x = arr[i];
            string y = arr[i];
            int j = public_key_;
            while (--j) {
                x = multiplication(x, y);
            }
            long int number = stol(x);
            number %= n_;
            cout << number << '\n';
        }
        return "";
    }
};

auto RSA::multiplication(string a, string b) -> string {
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
    for (i; i < size; i++) {
        ans += result[i] + '0';
    }
    return ans;
}

auto main() -> int {
    string encryption_text = "Amit Kumar";
    RSA rsa;
    rsa.encrypt_message(encryption_text);

    return 0;
}
