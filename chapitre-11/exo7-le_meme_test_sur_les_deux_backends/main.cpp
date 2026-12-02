#include <iostream>
#include <string>

int main()
{
    long long tolerance;
    int n;
    std::cin >> tolerance >> n;
    int divergents = 0;

    for (int i = 0; i < n; i++)
    {
        std::string nom;
        long long sim, casque;
        std::cin >> nom >> sim >> casque;

        long long ecart = sim - casque;
        if (ecart < 0)
        {
            ecart = -ecart;
        }

        std::string verdict;
        if (ecart == 0)
        {
            verdict = "IDENTIQUE";
        }
        else if (ecart <= tolerance)
        {
            verdict = "TOLERE";
        }
        else
        {
            verdict = "DIVERGE";
            divergents++;
        }
        std::cout << nom << " " << ecart << " " << verdict << "\n";
    }
    std::cout << "DIVERGENTS " << divergents << "\n";
    std::cout << "PROUVE " << ((n > 0 && divergents == 0) ? 1 : 0) << "\n";
    return 0;
}
