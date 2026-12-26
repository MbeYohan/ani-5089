#include <winsock2.h>
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <set>
#include <string>
#include <vector>

struct V { float x, y, z; };
struct Q { float x, y, z, w; };
struct Pose { V p; Q q; };
struct Paquet { uint32_t id, trame; Pose tete, gauche, droite; };
static_assert(sizeof(Paquet) == 92, "le paquet doit peser 92 octets");

V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V operator*(V a, float k) { return {a.x * k, a.y * k, a.z * k}; }
V croix(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }

V tourner(Q q, V v) {
    V u{q.x, q.y, q.z};
    V t = croix(u, v) * 2.0f;
    return v + t * q.w + croix(u, t);
}

const int L = 640, H = 480;
const float PRES = 0.02f;
std::vector<uint32_t> image(L * H);
std::vector<float> profondeur(L * H);

void effacer() {
    std::fill(image.begin(), image.end(), 0x202830u);
    std::fill(profondeur.begin(), profondeur.end(), 0.0f);
}

float cote(V a, V b, float x, float y) { return (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x); }

void triangle(V a, V b, V c, uint32_t couleur) {
    float aire = cote(a, b, c.x, c.y);
    if (std::fabs(aire) < 1e-6f) return;
    int x0 = (int)std::max(0.0f, std::min({a.x, b.x, c.x}));
    int x1 = (int)std::min(L - 1.0f, std::max({a.x, b.x, c.x}));
    int y0 = (int)std::max(0.0f, std::min({a.y, b.y, c.y}));
    int y1 = (int)std::min(H - 1.0f, std::max({a.y, b.y, c.y}));
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            float u = cote(b, c, x + 0.5f, y + 0.5f) / aire;
            float v = cote(c, a, x + 0.5f, y + 0.5f) / aire;
            float w = 1.0f - u - v;
            if (u < 0 || v < 0 || w < 0) continue;
            float z = u * a.z + v * b.z + w * c.z;
            if (z > profondeur[y * L + x]) {
                profondeur[y * L + x] = z;
                image[y * L + x] = couleur;
            }
        }
}

void boite(const Pose &pose, V centre, V taille, uint32_t couleur, const Pose &oeil) {
    Q inverse{-oeil.q.x, -oeil.q.y, -oeil.q.z, oeil.q.w};
    V coin[8];
    for (int i = 0; i < 8; i++) {
        V local{centre.x + taille.x * ((i & 1) ? 0.5f : -0.5f),
                centre.y + taille.y * ((i & 2) ? 0.5f : -0.5f),
                centre.z + taille.z * ((i & 4) ? 0.5f : -0.5f)};
        coin[i] = tourner(inverse, pose.p + tourner(pose.q, local) - oeil.p);
    }
    const int face[6][4] = {{0, 1, 3, 2}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 3, 7, 6}, {0, 2, 6, 4}, {1, 3, 7, 5}};
    const float ombre[6] = {1.0f, 0.8f, 0.45f, 0.9f, 0.65f, 0.65f};
    for (int f = 0; f < 6; f++) {
        uint32_t teinte = 0;
        for (int d = 0; d <= 16; d += 8)
            teinte |= (uint32_t)(((couleur >> d) & 255) * ombre[f]) << d;
        V ecran[8];
        int n = 0;
        for (int i = 0; i < 4; i++) {
            V a = coin[face[f][i]], b = coin[face[f][(i + 1) % 4]];
            bool aDevant = a.z <= -PRES, bDevant = b.z <= -PRES;
            V garde[2];
            int g = 0;
            if (aDevant) garde[g++] = a;
            if (aDevant != bDevant) garde[g++] = a + (b - a) * ((-PRES - a.z) / (b.z - a.z));
            for (int k = 0; k < g; k++) {
                float iz = -1.0f / garde[k].z;
                ecran[n++] = {L / 2 + L / 2 * garde[k].x * iz, H / 2 - L / 2 * garde[k].y * iz, iz};
            }
        }
        for (int i = 1; i + 1 < n; i++) triangle(ecran[0], ecran[i], ecran[i + 1], teinte);
    }
}

void gros(std::string &s, uint32_t v) {
    for (int d = 24; d >= 0; d -= 8) s += (char)(v >> d);
}
void morceau(std::string &png, const std::string &contenu) {
    gros(png, (uint32_t)contenu.size() - 4);
    png += contenu;
    uint32_t crc = 0xffffffffu;
    for (unsigned char o : contenu) {
        crc ^= o;
        for (int k = 0; k < 8; k++) crc = (crc & 1) ? 0xedb88320u ^ (crc >> 1) : crc >> 1;
    }
    gros(png, ~crc);
}
void ecrirePng(const char *nom) {
    std::string brut;
    for (int y = 0; y < H; y++) {
        brut += '\0';
        for (int x = 0; x < L; x++)
            for (int d = 16; d >= 0; d -= 8) brut += (char)(image[y * L + x] >> d);
    }
    std::string idat = "IDAT\x78\x01";
    for (size_t i = 0; i < brut.size(); i += 65535) {
        size_t n = std::min<size_t>(65535, brut.size() - i);
        idat += (char)(i + n == brut.size());
        idat += (char)n;
        idat += (char)(n >> 8);
        idat += (char)~n;
        idat += (char)(~n >> 8);
        idat.append(brut, i, n);
    }
    uint32_t a = 1, b = 0;
    for (unsigned char o : brut) {
        a = (a + o) % 65521;
        b = (b + a) % 65521;
    }
    gros(idat, (b << 16) | a);
    std::string png = "\x89PNG\r\n\x1a\n", ihdr = "IHDR";
    gros(ihdr, L);
    gros(ihdr, H);
    ihdr += std::string("\x08\x02\x00\x00\x00", 5);
    morceau(png, ihdr);
    morceau(png, idat);
    morceau(png, "IEND");
    std::ofstream(nom, std::ios::binary) << png;
}

const double ENVOI_MS = 50.0;
const double BORNE_MS = 100.0;

struct Suivi {
    double depart = 0, arrivee = 0, vitesse = 0, recu = 0;
    int trame = 0;

    double age(double t) const { return std::min(t - recu, BORNE_MS); }

    double affiche(double t) const {
        double a = age(t);
        if (a <= ENVOI_MS) return depart + (arrivee - depart) * a / ENVOI_MS;
        return arrivee + vitesse * (a - ENVOI_MS);
    }

    void recevoir(int numero, double position, double t) {
        if (numero <= trame) return;
        if (trame == 0) {
            depart = position;
        } else {
            depart = affiche(t);
            vitesse = (position - arrivee) / ((numero - trame) * ENVOI_MS);
        }
        arrivee = position;
        recu = t;
        trame = numero;
    }
};

void mesurerDebit() {
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    sockaddr_in ici{};
    ici.sin_family = AF_INET;
    ici.sin_addr.s_addr = inet_addr("127.0.0.1");
    bind(s, (sockaddr *)&ici, sizeof ici);
    int taille = sizeof ici;
    getsockname(s, (sockaddr *)&ici, &taille);

    std::ofstream fichier("debit.txt");
    const int cas[5][2] = {{2, 20}, {8, 20}, {16, 20}, {8, 72}, {16, 72}};
    for (const auto &c : cas) {
        long long total = 0;
        int octets = 0;
        for (int i = 0; i < c[0] * c[1]; i++) {
            Paquet p{};
            char tampon[256];
            sendto(s, (const char *)&p, sizeof p, 0, (sockaddr *)&ici, sizeof ici);
            octets = recv(s, tampon, sizeof tampon, 0);
            total += octets;
        }
        std::string ligne = "personnes : " + std::to_string(c[0]) + ", cadence : " + std::to_string(c[1]) +
                            ", octets : " + std::to_string(octets) + ", debit : " + std::to_string(total);
        fichier << ligne << '\n';
        std::cout << ligne << ", avec les en-tetes UDP et IPv4 : " << total + 28LL * c[0] * c[1] << '\n';
    }
    closesocket(s);
}

void mesurerInterpolation() {
    std::ofstream fichier("interpolation.txt");
    Suivi s;
    int prochain = 1;
    auto livrer = [&](double jusqua) {
        for (; prochain <= 7 && (prochain - 1) * ENVOI_MS <= jusqua; prochain++) {
            double arrive = (prochain - 1) * ENVOI_MS;
            if (prochain == 5) continue;
            if (prochain == 6) {
                double ecran = s.affiche(arrive);
                std::cout << "apres une perte, affiche " << ecran << " mm ; repartir de la derniere pose recue ("
                          << s.arrivee << " mm) ferait reculer de " << ecran - s.arrivee << " mm\n";
                std::cout << "vitesse sans tenir compte du trou : " << (250.0 - s.arrivee) / ENVOI_MS << " m/s\n";
            }
            s.recevoir(prochain, arrive, arrive);
        }
    };
    for (int img = 0; img < 30; img++) {
        double t = 50.0 + img * 1000.0 / 72.0;
        livrer(t);
        std::string ligne = "image : " + std::to_string(img) +
                            ", fraction : " + std::to_string(std::lround(s.age(t) * 1000.0 / ENVOI_MS)) +
                            ", position : " + std::to_string(std::lround(s.affiche(t)));
        fichier << ligne << '\n';
        std::cout << ligne << '\n';
    }
}

void photographierSaccade() {
    effacer();
    Pose oeil{{0.0f, 1.25f, 0.0f}, {0, 0, 0, 1}};
    for (int lisse = 0; lisse <= 1; lisse++) {
        Suivi s;
        int prochain = 1;
        std::set<long> distinctes;
        for (int img = 0; img < 29; img++) {
            double t = img * 1000.0 / 72.0;
            for (; (prochain - 1) * ENVOI_MS <= t; prochain++) {
                double arrive = (prochain - 1) * ENVOI_MS;
                s.recevoir(prochain, -750.0 + 3.0 * arrive, arrive);
            }
            if (img < 14) continue;
            double mm = lisse ? s.affiche(t) : s.arrivee;
            distinctes.insert(std::lround(mm));
            float clarte = 0.3f + 0.7f * (img - 14) / 14.0f;
            uint32_t couleur = (uint32_t)(255 * clarte) << (lisse ? 8 : 16);
            Pose poignet{{(float)(mm / 1000.0), lisse ? 1.13f : 1.37f, -0.55f - 0.0005f * (28 - img)}, {0, 0, 0, 1}};
            boite(poignet, {0, 0, 0}, {0.07f, 0.05f, 0.04f}, couleur, oeil);
        }
        std::cout << "interpolation " << (lisse ? "active" : "coupee") << " : 15 images, "
                  << distinctes.size() << " positions distinctes\n";
    }
    ecrirePng("saccade.png");
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    mesurerDebit();
    mesurerInterpolation();
    photographierSaccade();
    WSACleanup();
}
