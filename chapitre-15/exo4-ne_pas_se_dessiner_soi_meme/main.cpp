#include <iostream>
#include <set>
#include <string>

int main() {
    std::string moi;
    int n = 0;
    std::cin >> moi >> n;
    std::set<std::string> autres;
    int mesPaquets = 0;
    for (int i = 0; i < n; i++) {
        std::string expediteur;
        std::cin >> expediteur;
        std::string verdict;
        if (expediteur == moi) {
            verdict = "MOI";
            mesPaquets++;
        } else if (autres.insert(expediteur).second) {
            verdict = "DESSINE";
        } else {
            verdict = "DEJA VU";
        }
        std::cout << expediteur << ' ' << verdict << '\n';
    }
    std::cout << "PARTICIPANTS " << autres.size() << '\n';
    std::cout << "CUBES " << autres.size() * 3 << '\n';
    std::cout << "MES PAQUETS " << mesPaquets << '\n';
}
