#include <iostream>
#include <map>
#include <string>

int main() {
    int n = 0;
    std::cin >> n;
    std::map<std::string, long long> dernier;
    int appliques = 0, jetes = 0;
    for (int i = 1; i <= n; i++) {
        std::string expediteur;
        long long numero;
        std::cin >> expediteur >> numero;
        bool recent = numero > dernier[expediteur];
        if (recent) {
            dernier[expediteur] = numero;
            appliques++;
        } else {
            jetes++;
        }
        std::cout << i << ' ' << expediteur << ' ' << numero << ' '
                  << (recent ? "APPLIQUE" : "JETE") << '\n';
    }
    std::cout << "APPLIQUES " << appliques << '\n';
    std::cout << "JETES " << jetes << '\n';
}
