#include <iostream>
#include <string>

int main()
{
    long long echelle, budget;
    std::cin >> echelle >> budget;
    int n;
    std::cin >> n;

    int tiennent = 0;
    long long economises = 0;
    for (int i = 0; i < n; i++)
    {
        std::string nom;
        long long largeur, hauteur;
        std::cin >> nom >> largeur >> hauteur;

        long long w = largeur * echelle / 1000;
        long long h = hauteur * echelle / 1000;
        long long total = w * h * 2;
        long long totalPlein = largeur * hauteur * 2;

        bool tient = total <= budget;
        if (tient)
        {
            tiennent++;
        }
        economises += totalPlein - total;
        std::cout << nom << " " << w << " " << h << " " << total
                  << (tient ? " TIENT" : " DEPASSE") << "\n";
    }
    std::cout << "TIENNENT " << tiennent << "\n";
    std::cout << "ECONOMISES " << economises << "\n";
    return 0;
}
