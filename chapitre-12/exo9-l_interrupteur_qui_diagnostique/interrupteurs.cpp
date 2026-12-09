#include <cstdint>
#include <cstdio>
#include <cstdlib>

struct Interrupteurs {
    bool ombres;
    bool occlusion;
    bool bloom;
    bool taa;
};

uint64_t EnvU64(const char *nom, uint64_t defaut) {
    const char *texte = std::getenv(nom);
    if (texte == nullptr || *texte == '\0') {
        return defaut;
    }
    return static_cast<uint64_t>(std::atoll(texte));
}

Interrupteurs LireInterrupteurs() {
    Interrupteurs i;
    i.ombres = EnvU64("NK_XR_SHADOW", 1) != 0;
    i.occlusion = EnvU64("NK_XR_SSAO", 0) != 0;
    i.bloom = EnvU64("NK_XR_BLOOM", 0) != 0;
    i.taa = EnvU64("NK_XR_TAA", 1) != 0;
    return i;
}

int main() {
    const Interrupteurs i = LireInterrupteurs();
    std::printf("ombres %d\n", i.ombres);
    std::printf("occlusion %d\n", i.occlusion);
    std::printf("bloom %d\n", i.bloom);
    std::printf("taa %d\n", i.taa);
    return 0;
}
