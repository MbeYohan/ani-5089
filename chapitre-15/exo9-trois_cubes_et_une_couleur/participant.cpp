#include <winsock2.h>
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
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

struct Evenement { uint32_t id, type, numero, trame, pour; };
const uint32_t CAPTURE = 1, RECU = 2;
const int PORT_JEU = 7777;

struct Participant {
    Paquet depart, arrivee;
    DWORD recu;
};

Pose melanger(const Pose &a, const Pose &b, float t) {
    Q q = b.q;
    float c = a.q.x * q.x + a.q.y * q.y + a.q.z * q.z + a.q.w * q.w;
    if (c < 0) { q = {-q.x, -q.y, -q.z, -q.w}; c = -c; }
    float ka = 1 - t, kb = t;
    if (c < 0.9995f) {
        float angle = std::acos(c), s = std::sin(angle);
        ka = std::sin((1 - t) * angle) / s;
        kb = std::sin(t * angle) / s;
    }
    Q r{ka * a.q.x + kb * q.x, ka * a.q.y + kb * q.y, ka * a.q.z + kb * q.z, ka * a.q.w + kb * q.w};
    float n = std::sqrt(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
    return {a.p + (b.p - a.p) * t, {r.x / n, r.y / n, r.z / n, r.w / n}};
}

Paquet affiche(const Participant &p, DWORD maintenant) {
    float t = std::min(1.0f, (maintenant - p.recu) / 50.0f);
    Paquet r = p.arrivee;
    r.tete = melanger(p.depart.tete, p.arrivee.tete, t);
    r.gauche = melanger(p.depart.gauche, p.arrivee.gauche, t);
    r.droite = melanger(p.depart.droite, p.arrivee.droite, t);
    return r;
}

uint32_t couleurDe(uint32_t id) {
    const uint32_t palette[6] = {0xe0503c, 0x3cc864, 0x3c82f0, 0xf0c832, 0xc850dc, 0x32c8c8};
    return palette[(id % 16) % 6];
}

void chiffres(uint32_t valeur, int droite) {
    const int forme[10] = {075557, 026227, 071747, 071717, 055711, 074717, 074757, 071111, 075757, 075717};
    do {
        droite -= 24;
        for (int i = 0; i < 15; i++)
            if (forme[valeur % 10] >> (14 - i) & 1)
                for (int y = 0; y < 6; y++)
                    for (int x = 0; x < 6; x++)
                        image[(10 + i / 3 * 6 + y) * L + droite + i % 3 * 6 + x] = 0xffffff;
        valeur /= 10;
    } while (valeur);
}

LRESULT CALLBACK fenetreProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcA(h, m, w, l);
}

int main(int argc, char **argv) {
    char role = 'a';
    std::string destination = "255.255.255.255";
    bool montrerLeBogue = false;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--moi") montrerLeBogue = true;
        else if (a.size() == 1) role = a[0];
        else destination = a;
    }
    uint32_t monId = (GetCurrentProcessId() * 2654435761u ^ GetTickCount()) * 16 + (role - 'a') % 16;

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    BOOL oui = TRUE;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&oui, sizeof oui);
    setsockopt(s, SOL_SOCKET, SO_BROADCAST, (const char *)&oui, sizeof oui);
    u_long nonBloquant = 1;
    ioctlsocket(s, FIONBIO, &nonBloquant);
    sockaddr_in ici{}, vers{};
    ici.sin_family = vers.sin_family = AF_INET;
    ici.sin_port = vers.sin_port = htons(PORT_JEU);
    ici.sin_addr.s_addr = INADDR_ANY;
    vers.sin_addr.s_addr = inet_addr(destination.c_str());
    if (bind(s, (sockaddr *)&ici, sizeof ici) != 0) return 1;
    auto envoyer = [&](const void *d, int n) { sendto(s, (const char *)d, n, 0, (sockaddr *)&vers, sizeof vers); };

    WNDCLASSA classe{};
    classe.lpfnWndProc = fenetreProc;
    classe.hInstance = GetModuleHandleA(nullptr);
    classe.lpszClassName = "salle";
    RegisterClassA(&classe);
    RECT r{0, 0, L, H};
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    std::string titre = std::string("participant ") + role;
    HWND fenetre = CreateWindowA("salle", titre.c_str(), WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                 CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
                                 nullptr, nullptr, classe.hInstance, nullptr);
    HDC dc = GetDC(fenetre);

    float x = role == 'c' ? -1.0f : 0.0f;
    float z = role == 'a' ? 1.2f : role == 'b' ? -1.2f : -0.8f;
    float lacet = std::atan2(x, z), tangage = 0;

    std::map<uint32_t, Participant> autres;
    std::map<uint32_t, uint32_t> capturesVues;
    uint32_t trame = 0, numeroCapture = 0, instant = 0;
    DWORD dernierEnvoi = 0, debutCapture = 0, dernierRappel = 0, avant = GetTickCount();
    bool attendRecu = false, cEnfoncee = false, enregistrer = false;

    MSG msg{};
    while (msg.message != WM_QUIT) {
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) DispatchMessageA(&msg);
        DWORD maintenant = GetTickCount();
        float dt = (maintenant - avant) / 1000.0f;
        avant = maintenant;

        bool actif = GetForegroundWindow() == fenetre;
        auto touche = [&](int k) { return actif && (GetAsyncKeyState(k) & 0x8000); };
        if (touche(VK_LEFT)) lacet += 1.5f * dt;
        if (touche(VK_RIGHT)) lacet -= 1.5f * dt;
        if (touche('R')) tangage += 1.0f * dt;
        if (touche('F')) tangage -= 1.0f * dt;
        float avance = (touche(VK_UP) ? dt : 0) - (touche(VK_DOWN) ? dt : 0);
        x -= std::sin(lacet) * avance;
        z -= std::cos(lacet) * avance;

        float cl = std::cos(lacet / 2), sl = std::sin(lacet / 2);
        float ct = std::cos(tangage / 2), st = std::sin(tangage / 2);
        Pose tete{{x, 1.6f, z}, {cl * st, sl * ct, -sl * st, cl * ct}};
        Q corps{0, sl, 0, cl};
        float balance = std::sin(maintenant / 400.0f) * 0.1f;
        Q poignet{std::sin(balance * 2), 0, 0, std::cos(balance * 2)};
        Q main_{corps.w * poignet.x, corps.y * poignet.w, -corps.y * poignet.x, corps.w * poignet.w};
        Pose gauche{V{x, 1.6f, z} + tourner(corps, {-0.3f, -0.35f + balance, -0.4f}), main_};
        Pose droite{V{x, 1.6f, z} + tourner(corps, {0.3f, -0.35f - balance, -0.4f}), main_};

        if (maintenant - dernierEnvoi >= 50) {
            dernierEnvoi = maintenant;
            Paquet p{monId, ++trame, tete, gauche, droite};
            envoyer(&p, sizeof p);
        }

        bool c = touche('C');
        if (c && !cEnfoncee) {
            numeroCapture++;
            instant = trame;
            attendRecu = enregistrer = true;
            debutCapture = maintenant;
            dernierRappel = 0;
        }
        cEnfoncee = c;
        if (attendRecu && maintenant - dernierRappel >= 100) {
            dernierRappel = maintenant;
            Evenement e{monId, CAPTURE, numeroCapture, instant, 0};
            envoyer(&e, sizeof e);
            if (maintenant - debutCapture > 3000) attendRecu = false;
        }

        char tampon[128];
        int n;
        while ((n = recvfrom(s, tampon, sizeof tampon, 0, nullptr, nullptr)) > 0) {
            if (n == sizeof(Paquet)) {
                Paquet p;
                memcpy(&p, tampon, sizeof p);
                if (p.id == monId && !montrerLeBogue) continue;
                auto it = autres.find(p.id);
                if (it == autres.end()) {
                    autres[p.id] = {p, p, maintenant};
                } else if (p.trame > it->second.arrivee.trame) {
                    it->second = {affiche(it->second, maintenant), p, maintenant};
                }
            } else if (n == sizeof(Evenement)) {
                Evenement e;
                memcpy(&e, tampon, sizeof e);
                if (e.id == monId) continue;
                if (e.type == RECU && e.pour == monId) attendRecu = false;
                if (e.type == CAPTURE) {
                    Evenement reponse{monId, RECU, e.numero, e.trame, e.id};
                    envoyer(&reponse, sizeof reponse);
                    if (capturesVues[e.id] != e.numero) {
                        capturesVues[e.id] = e.numero;
                        instant = e.trame;
                        enregistrer = true;
                    }
                }
            }
        }
        for (auto it = autres.begin(); it != autres.end();)
            it = maintenant - it->second.recu > 3000 ? autres.erase(it) : std::next(it);

        effacer();
        Pose salle{{0, 0, 0}, {0, 0, 0, 1}};
        for (int i = -4; i <= 4; i++) boite(salle, {i * 0.5f, 0, 0}, {0.01f, 0.01f, 3.5f}, 0x808890, tete);
        for (int i = -3; i <= 3; i++) boite(salle, {0, 0, i * 0.5f}, {4.0f, 0.01f, 0.01f}, 0x808890, tete);
        boite(salle, {1.3f, 0.73f, 0}, {0.75f, 0.04f, 1.4f}, 0xa0763c, tete);
        for (const auto &paire : autres) {
            Paquet p = affiche(paire.second, maintenant);
            uint32_t couleur = couleurDe(paire.first);
            boite(p.tete, {0, 0, 0}, {0.22f, 0.16f, 0.18f}, couleur, tete);
            boite(p.tete, {0, 0, -0.108f}, {0.08f, 0.04f, 0.03f}, 0xffffff, tete);
            boite(p.gauche, {0, 0, 0}, {0.07f, 0.04f, 0.18f}, couleur, tete);
            boite(p.droite, {0, 0, 0}, {0.07f, 0.04f, 0.18f}, couleur, tete);
        }
        if (enregistrer) {
            enregistrer = false;
            chiffres(instant, L - 8);
            ecrirePng((std::string("vue-") + role + ".png").c_str());
        }
        BITMAPINFO info{};
        info.bmiHeader = {sizeof(BITMAPINFOHEADER), L, -H, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
        StretchDIBits(dc, 0, 0, L, H, 0, 0, L, H, image.data(), &info, DIB_RGB_COLORS, SRCCOPY);
        Sleep(5);
    }
    closesocket(s);
    WSACleanup();
}
