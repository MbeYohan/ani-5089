#include <winsock2.h>
#include <ws2tcpip.h>
#include <conio.h>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>

const int PORT_JEU = 7777;
const int PORT_BALISE = 7778;
const DWORD PEREMPTION_MS = 3000;

struct Hote {
    std::string nom;
    int port;
    DWORD derniere;
};

int main(int argc, char **argv) {
    std::string nom = argc > 1 ? argv[1] : "machine-a";
    bool diffusion = !(argc > 2 && std::string(argv[2]) == "--sans-diffusion");
    unsigned monId = GetCurrentProcessId() * 2654435761u ^ GetTickCount();

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    BOOL oui = TRUE;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&oui, sizeof oui);
    setsockopt(s, SOL_SOCKET, SO_BROADCAST, (const char *)&oui, sizeof oui);
    u_long nonBloquant = 1;
    ioctlsocket(s, FIONBIO, &nonBloquant);

    sockaddr_in ici{};
    ici.sin_family = AF_INET;
    ici.sin_port = htons(PORT_BALISE);
    ici.sin_addr.s_addr = INADDR_ANY;
    if (bind(s, (sockaddr *)&ici, sizeof ici) != 0) {
        std::cout << "port " << PORT_BALISE << " indisponible\n";
        return 1;
    }

    std::map<std::string, Hote> hotes;
    std::set<std::string> manuelles;
    std::string frappe;
    bool saisie = false;
    DWORD dernierEnvoi = 0;

    while (true) {
        DWORD maintenant = GetTickCount();
        bool redessiner = false;

        if (maintenant - dernierEnvoi >= 1000) {
            dernierEnvoi = maintenant;
            std::ostringstream balise;
            balise << "BALISE " << monId << ' ' << nom << ' ' << PORT_JEU;
            std::string texte = balise.str();

            std::set<std::string> cibles = manuelles;
            if (diffusion) cibles.insert("255.255.255.255");
            for (const auto &h : hotes) cibles.insert(h.first);
            for (const std::string &adresse : cibles) {
                sockaddr_in vers{};
                vers.sin_family = AF_INET;
                vers.sin_port = htons(PORT_BALISE);
                vers.sin_addr.s_addr = inet_addr(adresse.c_str());
                sendto(s, texte.data(), (int)texte.size(), 0, (sockaddr *)&vers, sizeof vers);
            }
            redessiner = true;
        }

        char tampon[256];
        sockaddr_in de{};
        int taille = sizeof de;
        int n;
        while ((n = recvfrom(s, tampon, sizeof tampon, 0, (sockaddr *)&de, &taille)) > 0) {
            std::istringstream lu(std::string(tampon, n));
            std::string marque, sonNom;
            unsigned id;
            int port;
            if (lu >> marque >> id >> sonNom >> port && marque == "BALISE" && id != monId)
                hotes[inet_ntoa(de.sin_addr)] = {sonNom, port, maintenant};
        }

        for (auto it = hotes.begin(); it != hotes.end();) {
            if (maintenant - it->second.derniere > PEREMPTION_MS) {
                it = hotes.erase(it);
                redessiner = true;
            } else {
                ++it;
            }
        }

        while (_kbhit()) {
            char c = (char)_getch();
            redessiner = true;
            if (saisie) {
                if (c == '\r') {
                    if (inet_addr(frappe.c_str()) != INADDR_NONE) manuelles.insert(frappe);
                    saisie = false;
                } else if (c == '\b') {
                    if (!frappe.empty()) frappe.pop_back();
                } else {
                    frappe += c;
                }
            } else if (c == 'm') {
                saisie = true;
                frappe.clear();
            } else if (c == 'l') {
                std::ofstream fichier("liste.txt");
                for (const auto &h : hotes)
                    fichier << "hote : " << h.second.nom << ", port : " << h.second.port
                            << ", age : " << maintenant - h.second.derniere << '\n';
            } else if (c == 'q') {
                closesocket(s);
                WSACleanup();
                return 0;
            }
        }

        if (redessiner) {
            std::system("cls");
            std::cout << nom << " | balises " << PORT_BALISE << " | jeu " << PORT_JEU
                      << " | diffusion " << (diffusion ? "active" : "coupee") << "\n\n";
            for (const auto &h : hotes)
                std::cout << "hote : " << h.second.nom << ", port : " << h.second.port
                          << ", age : " << maintenant - h.second.derniere
                          << "   (" << h.first << ")\n";
            if (hotes.empty()) std::cout << "aucun hote\n";
            for (const std::string &a : manuelles) std::cout << "adresse saisie : " << a << '\n';
            std::cout << "\nm saisir une adresse | l ecrire liste.txt | q quitter\n";
            if (saisie) std::cout << "adresse : " << frappe << "_\n";
            std::cout << std::flush;
        }
        Sleep(10);
    }
}
