#include <algorithm>
#include <iostream>
#include <string>

int main() {
    long long n = 0;
    std::cin >> n;

    long long economises = 0;
    long long suspectes = 0;

    for (long long i = 0; i < n; ++i) {
        std::string nom;
        long long objets = 0, groupes = 0, elimines = 0;
        std::cin >> nom >> objets >> groupes >> elimines;

        long long restants = std::max(objets - elimines, 0LL);
        long long sans = restants * 2;
        long long avec = std::min(groupes, restants) * 2;

        bool absentes = elimines == 0;
        if (absentes) ++suspectes;
        economises += sans - avec;

        std::cout << nom << ' ' << restants << ' ' << sans << ' ' << avec << ' '
                  << (absentes ? "AABB ABSENTES" : "OK") << '\n';
    }

    std::cout << "ECONOMISES " << economises << '\n';
    std::cout << "SUSPECTES " << suspectes << '\n';
    return 0;
}
