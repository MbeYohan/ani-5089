#include <iostream>
#include <string>

int main() {
    long long ref_largeur = 0, ref_hauteur = 0, ref_yeux = 0, ref_hertz = 0;
    std::cin >> ref_largeur >> ref_hauteur >> ref_yeux >> ref_hertz;

    long long debit_ref = ref_largeur * ref_hauteur * ref_yeux * ref_hertz;

    long long n = 0;
    std::cin >> n;

    long long plus_lourds = 0;

    for (long long i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0, hauteur = 0, yeux = 0, hertz = 0;
        std::cin >> nom >> largeur >> hauteur >> yeux >> hertz;

        long long debit = largeur * hauteur * yeux * hertz;
        long long rapport = debit_ref == 0 ? 0 : debit * 100 / debit_ref;
        if (rapport >= 200) ++plus_lourds;

        std::cout << nom << ' ' << debit << ' ' << rapport << '\n';
    }

    std::cout << "REFERENCE " << debit_ref << '\n';
    std::cout << "PLUS LOURDS " << plus_lourds << '\n';
    return 0;
}
