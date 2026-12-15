#include <cmath>
#include <cstdio>

#include "manche.h"

int main() {
    const float zone = 0.15f;
    const float vmax = 2.5f;
    const float manches[6] = {0.0f, 0.08f, 0.15f, 0.30f, 0.60f, 1.00f};

    std::printf("manche  seuillee  retiree   ecart (m/s)\n");
    for (float m : manches) {
        const float s = VitesseSeuillee(m, zone, vmax);
        const float r = VitesseRetiree(m, zone, vmax);
        std::printf("%6.2f  %8.4f  %7.4f   %.3e\n", m, s, r, std::fabs(s - r));
    }

    std::printf("\nmanche tire en arriere\n");
    std::printf("%6.2f  %8.4f  %7.4f\n", -0.30f, VitesseSeuillee(-0.30f, zone, vmax),
                VitesseRetiree(-0.30f, zone, vmax));

    std::printf("\nles deux axes traites separement\n");
    const float diagonales[2] = {1.00f, 0.14f};
    for (float m : diagonales) {
        const float axe = VitesseRetiree(m, zone, vmax);
        const float vitesse = std::sqrt(axe * axe + axe * axe);
        std::printf("manche (%.2f ; %.2f), longueur %.4f, vitesse %.4f m/s\n", m, m,
                    std::sqrt(2.0f * m * m), vitesse);
    }
}
