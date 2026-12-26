#include <iostream>
#include <map>
#include <string>

int main() {
    std::string hote;
    int n = 0;
    std::cin >> hote >> n;
    std::map<std::string, std::string> proprietaire;
    int refus = 0;
    for (int i = 1; i <= n; i++) {
        std::string acteur, action, objet;
        std::cin >> acteur >> action >> objet;
        if (proprietaire.count(objet) == 0) proprietaire[objet] = hote;
        std::string actuel = proprietaire[objet];
        std::string verdict;
        if (action == "SAISIR") {
            if (actuel == hote) {
                proprietaire[objet] = acteur;
                verdict = "ACCORDE";
            } else {
                verdict = actuel == acteur ? "DEJA A VOUS" : "TENU PAR " + actuel;
                refus++;
            }
        } else if (actuel == acteur) {
            proprietaire[objet] = hote;
            verdict = "RENDU";
        } else {
            verdict = "PAS A VOUS";
            refus++;
        }
        std::cout << i << ' ' << acteur << ' ' << action << ' ' << objet << ' ' << verdict << '\n';
    }
    int libres = 0;
    for (const auto &paire : proprietaire)
        if (paire.second == hote) libres++;
    std::cout << "REFUS " << refus << '\n';
    std::cout << "LIBRES " << libres << '\n';
}
