#include <iostream>
#include <string>

int main() {
    long long octetsPose = 0, poses = 0, entete = 0;
    int n = 0;
    std::cin >> octetsPose >> poses >> entete >> n;
    long long poids = octetsPose * poses + entete;
    long long maximum = 0, minimum = 0;
    for (int i = 0; i < n; i++) {
        std::string nom;
        long long personnes, cadence;
        std::cin >> nom >> personnes >> cadence;
        long long debit = poids * personnes * cadence;
        std::cout << nom << ' ' << poids << ' ' << debit << ' ' << debit * 100 / 1024 << '\n';
        if (i == 0 || debit > maximum) maximum = debit;
        if (i == 0 || debit < minimum) minimum = debit;
    }
    std::cout << "MAXIMUM " << maximum << '\n';
    std::cout << "RAPPORT " << (minimum == 0 ? 0 : maximum * 100 / minimum) << '\n';
}
