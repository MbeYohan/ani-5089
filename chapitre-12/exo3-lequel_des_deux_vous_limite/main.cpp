#include <iostream>
#include <string>

int main() {
    long long seuil = 0, cadence_min = 0;
    std::cin >> seuil >> cadence_min;

    long long n = 0;
    std::cin >> n;

    long long attentes = 0;
    long long saines = 0;

    for (long long i = 0; i < n; ++i) {
        std::string nom;
        long long gpu = 0, cpu = 0, cadence = 0;
        std::cin >> nom >> gpu >> cpu >> cadence;

        bool gpu_grand = gpu >= seuil;
        bool cpu_grand = cpu >= seuil;
        std::string verdict;

        if (gpu_grand && cpu_grand) {
            verdict = gpu >= cpu ? "LES DEUX GPU" : "LES DEUX CPU";
        } else if (gpu_grand) {
            verdict = "CARTE";
        } else if (cpu_grand) {
            verdict = "PROCESSEUR";
        } else if (cadence < cadence_min) {
            verdict = "ATTENTE";
            ++attentes;
        } else {
            verdict = "RIEN A FAIRE";
            ++saines;
        }

        std::cout << nom << ' ' << verdict << '\n';
    }

    std::cout << "ATTENTES " << attentes << '\n';
    std::cout << "SAINES " << saines << '\n';
    return 0;
}
