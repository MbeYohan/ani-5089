#include <cstdlib>
#include <iostream>

int main() {
    int cran = 0, seuil = 0, n = 0;
    std::cin >> cran >> seuil >> n;
    bool arme = true;
    int angle = 0;
    int crans = 0;
    int sansArmement = 0;
    for (int i = 1; i <= n; ++i) {
        int axe = 0;
        std::cin >> axe;
        int pivot = 0;
        if (std::abs(axe) < seuil) {
            arme = true;
        } else {
            ++sansArmement;
            if (arme) {
                pivot = axe < 0 ? -cran : cran;
                arme = false;
            }
        }
        if (pivot != 0) {
            ++crans;
        }
        angle += pivot;
        std::cout << i << ' ' << axe << ' ' << pivot << ' ' << angle << '\n';
    }
    std::cout << "CRANS " << crans << '\n';
    std::cout << "SANS ARMEMENT " << sansArmement << '\n';
}
