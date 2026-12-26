#include <iostream>
#include <map>
#include <string>
#include <vector>

int main() {
    long long peremption = 0;
    int h = 0;
    std::cin >> peremption >> h;
    std::vector<std::string> noms(h);
    for (std::string &nom : noms) std::cin >> nom;

    std::map<std::string, long long> dernier;
    int b = 0;
    std::cin >> b;
    for (int i = 0; i < b; i++) {
        long long instant;
        std::string hote;
        std::cin >> instant >> hote;
        if (dernier.count(hote) == 0 || instant > dernier[hote]) dernier[hote] = instant;
    }
    long long maintenant = 0;
    std::cin >> maintenant;

    int visibles = 0, perdus = 0;
    for (const std::string &nom : noms) {
        if (dernier.count(nom) == 0) {
            std::cout << nom << " JAMAIS VU\n";
            continue;
        }
        long long age = maintenant - dernier[nom];
        bool visible = age <= peremption;
        if (visible) visibles++;
        else perdus++;
        std::cout << nom << ' ' << dernier[nom] << ' ' << age << ' '
                  << (visible ? "VISIBLE" : "PERDU") << '\n';
    }
    std::cout << "VISIBLES " << visibles << '\n';
    std::cout << "PERDUS " << perdus << '\n';
}
