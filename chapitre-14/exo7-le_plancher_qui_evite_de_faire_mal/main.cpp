#include <iostream>
#include <string>

int main() {
    long long minimale;
    int n;
    std::cin >> minimale >> n;

    int planchers = 0;
    int dangereux = 0;

    for (int i = 0; i < n; i++) {
        std::string nom;
        long long distance;
        std::cin >> nom >> distance;

        long long retenue = distance > minimale ? distance : minimale;
        long long gainAvec = 0;
        if (retenue != 0) {
            gainAvec = minimale * 1000 / retenue;
        }

        std::string gainSans = "INFINI";
        bool danger = true;
        if (distance != 0) {
            long long g = minimale * 1000 / distance;
            gainSans = std::to_string(g);
            danger = g >= 10000;
        }

        const char* verdict = "OK";
        if (distance < minimale) {
            verdict = "PLANCHER";
            planchers++;
        }
        if (danger) dangereux++;

        std::cout << nom << " " << gainAvec << " " << gainSans << " " << verdict << "\n";
    }

    std::cout << "PLANCHERS " << planchers << "\n";
    std::cout << "DANGEREUX " << dangereux << "\n";
    return 0;
}
