#include <iostream>
#include <string>

int main() {
    int n = 0;
    std::cin >> n;
    int fautes = 0, correctes = 0;
    for (int i = 0; i < n; i++) {
        std::string donnee, canal;
        std::cin >> donnee >> canal;
        bool etat = donnee == "POSE_TETE" || donnee == "POSE_MAINS";
        bool evenement = donnee == "OBJET_PRIS" || donnee == "MUR_POSE" || donnee == "ARRIVEE";
        if (!etat && !evenement) {
            std::cout << donnee << " INCONNUE INCONNU\n";
            continue;
        }
        std::string verdict = "OK";
        if (etat && canal == "FIABLE") verdict = "TROP CHER";
        if (evenement && canal == "NON_FIABLE") verdict = "PERDU UN JOUR";
        if (verdict == "OK") correctes++;
        else fautes++;
        std::cout << donnee << ' ' << (etat ? "ETAT" : "EVENEMENT") << ' ' << verdict << '\n';
    }
    std::cout << "FAUTES " << fautes << '\n';
    std::cout << "CORRECTES " << correctes << '\n';
}
