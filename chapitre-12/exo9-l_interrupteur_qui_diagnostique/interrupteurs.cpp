#include "NKRenderer/NkRenderer.h"

#include <cstdlib>

using namespace nkentseu::renderer;

namespace {

bool LireInterrupteur(const char *nom, bool &cible) {
    const char *texte = std::getenv(nom);
    if (texte == nullptr || *texte == '\0') {
        return false;
    }
    cible = std::atoll(texte) != 0;
    return true;
}

}

void InterrupteurOmbres(NkLightDesc &soleil) {
    bool allume = true;
    LireInterrupteur("NK_XR_SHADOW", allume);
    soleil.castShadow = allume;
}

void InterrupteursPostTraitement(NkRendererConfig &cfg) {
    bool valeur = false;
    if (LireInterrupteur("NK_XR_SSAO", valeur)) {
        cfg.postProcess.ssao = valeur;
    }
    if (LireInterrupteur("NK_XR_BLOOM", valeur)) {
        cfg.postProcess.bloom = valeur;
    }
    if (LireInterrupteur("NK_XR_TAA", valeur)) {
        cfg.postProcess.taa = valeur;
    }
}
