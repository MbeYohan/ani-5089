#include <iostream>
#include <string>

int main()
{
    int n;
    std::cin >> n;
    int casques = 0;
    int hybrides = 0;

    for (int i = 0; i < n; i++)
    {
        std::string nom;
        int casque, carte, logiciel, nettoie;
        std::cin >> nom >> casque >> carte >> logiciel >> nettoie;

        std::string niveau = "AUCUN";
        int descentes = 3;
        if (casque)
        {
            niveau = "CASQUE";
            descentes = 0;
        }
        else if (carte)
        {
            niveau = "CARTE";
            descentes = 1;
        }
        else if (logiciel)
        {
            niveau = "LOGICIEL";
            descentes = 2;
        }

        bool hybride = descentes >= 1 && !nettoie;
        if (niveau == "CASQUE")
        {
            casques++;
        }
        if (hybride)
        {
            hybrides++;
        }
        std::cout << nom << " " << niveau << " " << descentes
                  << (hybride ? " HYBRIDE" : " PROPRE") << "\n";
    }
    std::cout << "CASQUES " << casques << "\n";
    std::cout << "HYBRIDES " << hybrides << "\n";
    return 0;
}
