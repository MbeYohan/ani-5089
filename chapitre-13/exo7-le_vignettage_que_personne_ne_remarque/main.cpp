#include <iostream>

int main() {
    long long maxi = 0, duree = 0, pas = 0;
    int n = 0;
    std::cin >> maxi >> duree >> pas >> n;
    long long increment = maxi * pas / duree;
    if (increment == 0 && maxi != 0) {
        increment = 1;
    }
    long long intensite = 0;
    int plein = 0;
    int pleines = 0;
    for (int i = 1; i <= n; ++i) {
        int bouge = 0;
        std::cin >> bouge;
        if (bouge == 1) {
            intensite += increment;
            if (intensite > maxi) {
                intensite = maxi;
            }
        } else {
            intensite -= increment;
            if (intensite < 0) {
                intensite = 0;
            }
        }
        if (intensite == maxi) {
            ++pleines;
            if (plein == 0) {
                plein = i;
            }
        }
        std::cout << i << ' ' << intensite << '\n';
    }
    std::cout << "PLEIN " << plein << '\n';
    std::cout << "PLEINES " << pleines << '\n';
}
