#include <iostream>

int main() {
    long long vitesse = 0, defaut = 0;
    int n = 0;
    std::cin >> vitesse >> defaut >> n;
    int bornes = 0;
    long long total = 0;
    for (int i = 0; i < n; ++i) {
        long long pas = 0;
        std::cin >> pas;
        bool refuse = pas < 0 || pas > 250000;
        if (refuse) {
            pas = defaut;
            ++bornes;
        }
        long long distance = vitesse * pas / 1000000;
        total += distance;
        std::cout << pas << ' ' << distance << ' ' << (refuse ? "BORNE" : "OK") << '\n';
    }
    std::cout << "BORNES " << bornes << '\n';
    std::cout << "TOTAL " << total << '\n';
}
