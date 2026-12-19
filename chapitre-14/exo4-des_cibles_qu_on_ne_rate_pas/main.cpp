#include <iostream>
#include <string>

int main() {
    long long facteur, reference;
    int n;
    std::cin >> facteur >> reference >> n;

    long long angleMinimal = facteur * reference;
    int tropPetites = 0;

    for (int i = 0; i < n; i++) {
        std::string nom;
        long long largeur, distance;
        std::cin >> nom >> largeur >> distance;

        long long angle = 0;
        if (distance != 0) {
            angle = largeur * 5700 / distance;
        }
        long long largeurMinimale = angleMinimal * distance / 5700;

        const char* verdict;
        if (angle >= angleMinimal) {
            verdict = "ASSEZ GRANDE";
        } else {
            verdict = "TROP PETITE";
            tropPetites++;
        }

        std::cout << nom << " " << angle << " " << largeurMinimale << " " << verdict << "\n";
    }

    std::cout << "TROP PETITES " << tropPetites << "\n";
    std::cout << "MINIMUM ANGLE " << angleMinimal << "\n";
    return 0;
}
