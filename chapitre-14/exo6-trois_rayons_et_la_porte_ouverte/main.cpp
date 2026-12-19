#include <iostream>
#include <string>

int main() {
    int n;
    std::cin >> n;

    int partiels = 0;
    int sauts = 0;

    for (int i = 0; i < n; i++) {
        std::string nom;
        int centre, haut, cote;
        long long volume;
        std::cin >> nom >> centre >> haut >> cote >> volume;

        int bloques = centre + haut + cote;
        long long occlusion = bloques * 1000 / 3;
        long long volumeFinal = volume * (1000 - occlusion) / 1000;
        long long occlusionUnRayon = centre ? 1000 : 0;

        const char* verdict;
        if (bloques == 0) {
            verdict = "LIBRE";
        } else if (bloques == 3) {
            verdict = "OCCLUS";
        } else {
            verdict = "PARTIEL";
            partiels++;
        }

        long long ecart = occlusion - occlusionUnRayon;
        if (ecart < 0) ecart = -ecart;
        if (ecart > 333) sauts++;

        std::cout << nom << " " << occlusion << " " << volumeFinal << " " << occlusionUnRayon << " " << verdict << "\n";
    }

    std::cout << "PARTIELS " << partiels << "\n";
    std::cout << "SAUTS " << sauts << "\n";
    return 0;
}
