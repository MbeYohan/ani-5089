#include <iostream>
#include <string>

long long pixels_par_oeil(long long largeur, long long hauteur, long long echelle) {
    long long l = largeur * echelle / 1000;
    long long h = hauteur * echelle / 1000;
    return l * h;
}

int main() {
    long long fixe = 0, pente = 0, budget = 0;
    std::cin >> fixe >> pente >> budget;

    long long n = 0;
    std::cin >> n;

    long long tiennent = 0;

    for (long long i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0, hauteur = 0, echelle = 0;
        std::cin >> nom >> largeur >> hauteur >> echelle;

        long long pixels = pixels_par_oeil(largeur, hauteur, echelle);
        long long gpu = fixe + pente * pixels / 1000000;
        bool tient = gpu <= budget;
        if (tient) ++tiennent;

        std::string meilleure = "AUCUNE";
        for (long long e = 2000; e >= 200; e -= 5) {
            long long p = pixels_par_oeil(largeur, hauteur, e);
            if (fixe + pente * p / 1000000 <= budget) {
                meilleure = std::to_string(e);
                break;
            }
        }

        std::cout << nom << ' ' << pixels << ' ' << gpu << ' '
                  << (tient ? "TIENT" : "DEPASSE") << ' ' << meilleure << '\n';
    }

    std::cout << "TIENNENT " << tiennent << '\n';
    return 0;
}
