#include <iostream>
#include <string>

int main()
{
    int n;
    std::cin >> n;
    int casques = 0;
    int replis = 0;
    int refus = 0;
    for (int i = 0; i < n; i++)
    {
        std::string nom;
        int env, loader, direct, sim;
        std::cin >> nom >> env >> loader >> direct >> sim;

        std::string chemin = "AUCUN";
        if (env)
        {
            chemin = "ENV";
        }
        else if (loader)
        {
            chemin = "LOADER";
        }
        else if (direct)
        {
            chemin = "DIRECT";
        }
        else if (sim)
        {
            chemin = "SIM";
        }

        if (chemin == "SIM")
        {
            replis++;
        }
        else if (chemin == "AUCUN")
        {
            refus++;
        }
        else
        {
            casques++;
        }
        std::cout << nom << " " << chemin << "\n";
    }
    std::cout << "CASQUES " << casques << "\n";
    std::cout << "REPLIS " << replis << "\n";
    std::cout << "REFUS " << refus << "\n";
    return 0;
}
