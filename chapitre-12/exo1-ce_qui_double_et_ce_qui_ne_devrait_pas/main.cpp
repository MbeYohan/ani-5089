#include <iostream>
#include <string>

int main() {
    long long n = 0;
    std::cin >> n;

    long long mono = 0;
    long long stereo = 0;

    for (long long i = 0; i < n; ++i) {
        std::string nom;
        long long cout_us = 0;
        int depend = 0;
        std::cin >> nom >> cout_us >> depend;

        long long cout_stereo = depend == 1 ? cout_us * 2 : cout_us;

        mono += cout_us;
        stereo += cout_stereo;
        std::cout << nom << ' ' << cout_stereo << '\n';
    }

    long long fautif = mono * 2;

    std::cout << "MONO " << mono << '\n';
    std::cout << "STEREO " << stereo << '\n';
    std::cout << "FAUTIF " << fautif << '\n';
    std::cout << "GASPILLE " << fautif - stereo << '\n';
    return 0;
}
