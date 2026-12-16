#include <iostream>
#include <cmath>
using namespace std;

bool isPrime(int n) {
    if (n < 2) return false;
    if (n == 2) return true;
    if (n % 2 == 0) return false;
    int limit = (int)sqrt((double)n);
    for (int i = 3; i <= limit; i += 2) {
        if (n % i == 0) return false;
    }
    return true;
}

int makeOddPalindrome(int half) {
    int pal = half;
    half /= 10; 
    while (half > 0) {
        pal = pal * 10 + half % 10;
        half /= 10;
    }
    return pal;
}

int main() {
    int a, b;
    cin >> a >> b;

    bool printed11 = false;

    for (int half = 1; half <= 9999; half++) {
        int pal = makeOddPalindrome(half);
        if (pal > b) break;

        if (!printed11 && 11 >= a && 11 <= b && pal > 11) {
            cout << 11 << "\n";
            printed11 = true;
        }

        if (pal >= a && isPrime(pal)) {
            cout << pal << "\n";
        }
    }

    if (!printed11 && a <= 11 && 11 <= b) {
        cout << 11 << "\n";
    }

    return 0;
}
