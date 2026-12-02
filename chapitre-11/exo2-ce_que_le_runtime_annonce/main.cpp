#include <iostream>
#include <string>
#include <vector>

int main()
{
    int e;
    std::cin >> e;
    std::vector<std::string> offertes(e);
    for (std::string &extension : offertes)
    {
        std::cin >> extension;
    }

    int f;
    std::cin >> f;
    int renoncees = 0;
    for (int i = 0; i < f; i++)
    {
        std::string fonction, exigee;
        std::cin >> fonction >> exigee;

        bool disponible = false;
        for (const std::string &extension : offertes)
        {
            if (extension == exigee)
            {
                disponible = true;
            }
        }
        if (!disponible)
        {
            renoncees++;
        }
        std::cout << fonction << (disponible ? " DISPONIBLE" : " RENONCEE") << "\n";
    }
    std::cout << "OFFERTES " << e << "\n";
    std::cout << "RENONCEES " << renoncees << "\n";
    return 0;
}
