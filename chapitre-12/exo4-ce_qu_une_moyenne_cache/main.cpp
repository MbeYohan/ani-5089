#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    long long budget = 0, n = 0;
    std::cin >> budget >> n;

    std::vector<long long> durees;
    for (long long i = 0; i < n; ++i) {
        long long d = 0;
        std::cin >> d;
        durees.push_back(d);
    }

    long long moyenne = 0, mediane = 0, maximum = 0;
    long long depassements = 0, pire_suite = 0;

    if (!durees.empty()) {
        long long somme = 0;
        long long suite = 0;
        for (long long d : durees) {
            somme += d;
            maximum = std::max(maximum, d);
            if (d > budget) {
                ++depassements;
                ++suite;
                pire_suite = std::max(pire_suite, suite);
            } else {
                suite = 0;
            }
        }
        moyenne = somme / static_cast<long long>(durees.size());

        std::vector<long long> triees = durees;
        std::sort(triees.begin(), triees.end());
        size_t t = triees.size();
        if (t % 2 == 1) {
            mediane = triees[t / 2];
        } else {
            mediane = (triees[t / 2 - 1] + triees[t / 2]) / 2;
        }
    }

    std::cout << "MOYENNE " << moyenne << '\n';
    std::cout << "MEDIANE " << mediane << '\n';
    std::cout << "MAXIMUM " << maximum << '\n';
    std::cout << "DEPASSEMENTS " << depassements << '\n';
    std::cout << "PIRE SUITE " << pire_suite << '\n';
    return 0;
}
