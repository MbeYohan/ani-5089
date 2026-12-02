#include "NKXR/NKXR.h"
#include "NKLogger/NkLog.h"

using namespace nkentseu;
using namespace nkentseu::xr;

NkXrSession *RepliSimulateur(NkXrSessionDesc &desc)
{
    desc.backend = NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
    return NkXrSession::Create(desc);
}

NkXrSession *CreerSession(NkXrSessionDesc &desc, bool &casqueObtenu)
{
    const bool casqueDemande = (desc.backend == NkXrBackendType::NK_XR_BACKEND_OPENXR);

    if (casqueDemande)
    {
        logger.Info("[fabrique] Backend demandé : OPENXR. Tout repli sur le simulateur sera journalisé.");
    }
    else
    {
        logger.Info("[fabrique] Backend demandé : SIMULATEUR, aucun casque ne sera ouvert.");
    }

    NkXrSession *session = NkXrSession::Create(desc);
    casqueObtenu = casqueDemande && session != nullptr;

    if (session == nullptr && casqueDemande)
    {
        logger.Warn("[fabrique] OpenXR indisponible, repli sur le SIMULATEUR.");
        session = RepliSimulateur(desc);
    }
    return session;
}
