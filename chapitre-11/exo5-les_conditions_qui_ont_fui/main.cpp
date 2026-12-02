#include <iostream>
#include <string>

int main()
{
    int n;
    std::cin >> n;
    int fuites = 0;
    int branches = 0;

    for (int i = 0; i < n; i++)
    {
        std::string fichier, zone;
        int b;
        std::cin >> fichier >> zone >> b;

        std::string verdict = "OK";
        if (b > 0)
        {
            if (zone == "FABRIQUE" && b > 1)
            {
                verdict = "TROP";
            }
            else if (zone == "INIT" && b > 3)
            {
                verdict = "TROP";
            }
            else if (zone == "BOUCLE" || zone == "SCENE")
            {
                verdict = "A FUI";
                fuites++;
            }
        }
        branches += b;
        std::cout << fichier << " " << verdict << "\n";
    }
    std::cout << "FUITES " << fuites << "\n";
    std::cout << "BRANCHES " << branches << "\n";
    return 0;
}
