#include "NKXR/NKXR.h"

#include <cmath>
#include <cstdio>

using namespace nkentseu;
using namespace nkentseu::xr;

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        std::printf("usage : test <fichier-de-sortie>\n");
        return 2;
    }

    NkXrSessionDesc desc;
    desc.window = nullptr;
    desc.simulator.poseFixed = true;
    desc.simulator.yawDegrees = 30.f;
    desc.simulator.pitchDegrees = 0.f;
    desc.simulator.position = {0.25f, 1.62f, -0.40f};

    NkXrSession *session = NkXrSession::Create(desc);
    if (session == nullptr || !session->Begin())
    {
        std::printf("session non créée, aucun relevé écrit\n");
        return 2;
    }

    NkXrSwapchainDesc scDesc;
    scDesc.width = 640u;
    scDesc.height = 720u;
    scDesc.imageCount = 3u;
    NkXrSwapchain *swapchain = session->CreateSwapchain(scDesc);
    if (swapchain == nullptr)
    {
        std::printf("swapchain refusée, aucun relevé écrit\n");
        return 2;
    }

    const double yaw = 30.0 * 3.14159265358979323846 / 180.0;
    const double demiEcart = 0.063 / 2.0;
    const long attenduX = std::lround((0.25 - demiEcart * std::cos(yaw)) * 1000.0);
    const long attenduY = std::lround(1.62 * 1000.0);

    FILE *sortie = std::fopen(argv[1], "wb");
    if (sortie == nullptr)
    {
        std::printf("impossible d'écrire %s\n", argv[1]);
        return 2;
    }

    NkXrSpace stage(NkXrSpaceType::NK_XR_SPACE_STAGE);
    long long premier = 0;
    long long periode = 0;
    long long depart = 0;
    int ecarts = 0;

    for (int trame = 0; trame < 10; trame++)
    {

        if (trame > 0)
        {
            const long long cible = depart + trame * periode;
            while (static_cast<long long>(NkXrSession::Now()) < cible)
            {
            }
        }

        NkXrFrameState frame;
        if (!session->WaitFrame(frame) || !session->BeginFrame())
        {
            std::printf("WaitFrame ou BeginFrame refusé à la trame %d\n", trame);
            return 2;
        }
        if (trame == 0)
        {
            premier = frame.predictedDisplayTime;
            periode = frame.predictedDisplayPeriod;
            depart = static_cast<long long>(NkXrSession::Now());
        }

        uint32 image = 0;
        swapchain->AcquireImage(image);
        swapchain->ReleaseImage();

        NkXrView vues[NK_XR_EYE_COUNT];
        session->LocateViews(stage, frame.predictedDisplayTime, vues);

        NkXrLayerProjection couche;
        couche.views[0].swapchain = swapchain;
        couche.views[1].swapchain = swapchain;
        NkXrFrameEndInfo fin;
        fin.displayTime = frame.predictedDisplayTime;
        fin.projection = &couche;
        session->EndFrame(fin);

        const long long ecart = static_cast<long long>(frame.predictedDisplayTime) - premier;
        const long long tranche = (ecart + periode / 2) / periode;
        const long long instant = tranche * periode / 1000;
        const long x = std::lround(vues[0].position.x * 1000.0f);
        const long y = std::lround(vues[0].position.y * 1000.0f);

        std::fprintf(sortie, "trame : %d, instant : %lld, image : %u, x : %ld, y : %ld\n", trame, instant,
                     static_cast<unsigned>(image), x, y);

        if (tranche != trame || image != static_cast<uint32>(trame % 3) || x != attenduX || y != attenduY)
        {
            ecarts++;
        }
    }
    std::fclose(sortie);

    session->DestroySwapchain(swapchain);
    session->RequestExit();
    session->End();
    NkXrSession::Destroy(session);

    std::printf("dix trames écrites dans %s, écarts avec le calcul à la main : %d\n", argv[1], ecarts);
    return ecarts == 0 ? 0 : 1;
}
