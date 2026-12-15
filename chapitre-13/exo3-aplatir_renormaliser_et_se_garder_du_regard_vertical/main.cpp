#include <iostream>
#include <string>

long long RacineEntiere(long long s) {
    long long r = 0;
    while ((r + 1) * (r + 1) <= s) {
        ++r;
    }
    return r;
}

int main() {
    int n = 0;
    std::cin >> n;
    int verticaux = 0;
    int utilisables = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long x = 0, y = 0, z = 0;
        std::cin >> nom >> x >> y >> z;
        long long longueur = RacineEntiere(x * x + z * z);
        if (longueur <= 100) {
            ++verticaux;
            std::cout << nom << " REGARD VERTICAL\n";
            continue;
        }
        long long ax = x * 1000 / longueur;
        long long az = z * 1000 / longueur;
        long long dx = -az;
        long long dz = ax;
        ++utilisables;
        std::cout << nom << ' ' << ax << ' ' << az << ' ' << dx << ' ' << dz << '\n';
    }
    std::cout << "VERTICAUX " << verticaux << '\n';
    std::cout << "UTILISABLES " << utilisables << '\n';
}
