#include <cstdlib>
#include <iostream>
#include <vector>

int main() {
    long long images = 0;
    int n = 0;
    std::cin >> images >> n;
    std::vector<long long> positions(n);
    for (long long &p : positions) std::cin >> p;

    long long numero = 0, saut = 0;
    for (int s = 0; s + 1 < n; s++) {
        long long depart = positions[s], arrivee = positions[s + 1];
        for (long long i = 0; i < images; i++) {
            std::cout << numero << ' ' << i * 1000 / images << ' '
                      << depart + (arrivee - depart) * i / images << '\n';
            numero++;
        }
        long long ecart = std::llabs(arrivee - depart);
        if (ecart > saut) saut = ecart;
    }
    if (n > 0) {
        std::cout << numero << " 1000 " << positions[n - 1] << '\n';
        numero++;
    }
    std::cout << "IMAGES " << numero << '\n';
    std::cout << "SAUT " << saut << '\n';
}
