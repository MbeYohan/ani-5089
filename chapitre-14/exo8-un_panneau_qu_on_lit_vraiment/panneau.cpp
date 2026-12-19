#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Text/NkTextRenderer.h"

#include "NKXR/NKXR.h"

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "Panneau"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace calc {
	constexpr double kPi = 3.14159265358979;
	constexpr double kDistanceDepart = 750.0;
	constexpr int kMaxCaracteres = 100;
	const char *const kLignes[4] = { "Salle de jeux", "4 postes de jeu", "Ouvert de 14 h a 22 h",
									 "Sortie : porte a gauche" };

	double HauteurLettreMm(double distanceMm) { return distanceMm / 57.0; }

	double PixelsDeLettre(double hauteurMm, double distanceMm, double pixelsParDegre) {
		return std::atan(hauteurMm / distanceMm) * 180.0 / kPi * pixelsParDegre;
	}

	const char *Verdict(double pixels) {
		if (pixels < 10.0) return "ILLISIBLE";
		if (pixels < 20.0) return "PENIBLE";
		return "LISIBLE";
	}

	int NombreDeCaracteres() {
		int n = 0;
		for (const char *ligne : kLignes) n += (int)std::strlen(ligne);
		return n;
	}

	std::string Fr(double v, int decimales) {
		char tampon[64];
		std::snprintf(tampon, sizeof(tampon), "%.*f", decimales, v);
		std::string s = tampon;
		for (size_t i = 0; i < s.size(); ++i) if (s[i] == '.') s[i] = ',';
		return s;
	}

	void EcrireReponse(double pixelsParDegre) {
		const double h = HauteurLettreMm(kDistanceDepart);
		const double distances[3] = { 750.0, 1500.0, 3000.0 };
		FILE *f = std::fopen("reponse.txt", "w");
		if (f == nullptr) return;

		std::fprintf(f, "Ma hauteur de lettre :\n");
		std::fprintf(f, "La règle donne la distance divisée par 57. Mon panneau est à 750 mm, donc 750 / 57 = %s mm, "
						"soit un degré d'angle. Je garde ces %s mm aux trois distances, 750, 1500 et 3000 mm. "
						"Le programme calcule cette valeur, elle n'est écrite nulle part. "
						"La densité de mon rendu est de %s pixels par degré, tirée du champ de vision de l'oeil "
						"gauche et de la largeur de la fenêtre.\n\n",
					 Fr(h, 1).c_str(), Fr(h, 1).c_str(), Fr(pixelsParDegre, 1).c_str());

		std::fprintf(f, "A quelle distance ca cesse d'etre lisible :\n");
		double premiereLimite = -1.0;
		for (double d : distances) {
			const double px = PixelsDeLettre(h, d, pixelsParDegre);
			std::fprintf(f, "A %d mm la lettre fait %s pixels de haut : %s. ", (int)d, Fr(px, 2).c_str(), Verdict(px));
			if (premiereLimite < 0.0 && px < 20.0) premiereLimite = d;
		}
		const double limite = h / std::tan(20.0 / pixelsParDegre * kPi / 180.0);
		if (premiereLimite > 0.0) {
			std::fprintf(f, "La lecture cesse à %d mm. Le seuil de 20 pixels tombe à environ %s mm pour cette lettre.\n\n",
						 (int)premiereLimite, Fr(limite, 0).c_str());
		} else {
			std::fprintf(f, "Le texte reste lisible aux trois distances : la lettre est trop grande pour ce test.\n\n");
		}

		std::fprintf(f, "Ce que j'ai supprime du texte :\n");
		std::fprintf(f, "Une affiche de salle faite pour un écran porterait aussi les tarifs, le règlement et les contacts. "
						"J'ai retiré tout cela et gardé ce qu'on cherche en entrant : le nom, le nombre de postes, "
						"les horaires, la sortie. Le panneau compte %d caractères, sous la limite de %d.\n",
					 NombreDeCaracteres(), kMaxCaracteres);
		std::fclose(f);
	}
}

namespace {

	struct Panneau {
		float32 x, y, l, h;
	};

	constexpr float32 kProche = 0.05f;
	constexpr float32 kLargeur = 0.30f;
	constexpr float32 kHauteur = 0.14f;

	NkVec3f VersOeil(const nkxr::NkXrView &vue, const NkVec3f &monde) {
		return vue.orientation.Conjugate() * (monde - vue.position);
	}

	NkVec2f Projeter(const nkxr::NkXrView &vue, const Panneau &p, const NkVec3f &local) {
		const float32 tx = local.x / -local.z;
		const float32 ty = local.y / -local.z;
		const float32 gauche = math::NkTan(vue.fov.angleLeft), droite = math::NkTan(vue.fov.angleRight);
		const float32 haut = math::NkTan(vue.fov.angleUp), bas = math::NkTan(vue.fov.angleDown);
		const float32 u = (tx - gauche) / (droite - gauche);
		const float32 v = (haut - ty) / (haut - bas);
		return { p.x + u * p.l, p.y + v * p.h };
	}

	void DessinerPanneau(NkRenderer *rEcran, NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p,
						 const NkVec3f &centre) {
		const NkVec3f local = VersOeil(vue, centre);
		if (local.z > -kProche) return;
		const float32 distance = -local.z;

		const float32 hautTan = math::NkTan(vue.fov.angleUp), basTan = math::NkTan(vue.fov.angleDown);
		const float32 pixelsParRadian = p.h / (hautTan - basTan);
		const double hauteurLettreM = calc::HauteurLettreMm(calc::kDistanceDepart) / 1000.0;
		const float32 em = (float32)(hauteurLettreM / 0.7);
		const float32 taillePx = em / distance * pixelsParRadian;

		const float32 mx = kLargeur * 0.5f, my = kHauteur * 0.5f;
		const NkVec2f hg = Projeter(vue, p, VersOeil(vue, { centre.x - mx, centre.y + my, centre.z }));
		const NkVec2f bd = Projeter(vue, p, VersOeil(vue, { centre.x + mx, centre.y - my, centre.z }));
		r2d->FillRect({ hg.x, hg.y, bd.x - hg.x, bd.y - hg.y }, { 0.05f, 0.07f, 0.12f, 1.f });
		r2d->DrawRect({ hg.x, hg.y, bd.x - hg.x, bd.y - hg.y }, { 0.5f, 0.5f, 0.55f, 1.f }, 1.f);

		NkTextRenderer *texte = rEcran->GetTextRenderer();
		const NkFontHandle police = texte->GetDefaultFont();
		const float32 marge = 0.015f, interligne = em * 1.4f;
		for (int i = 0; i < 4; ++i) {
			const NkVec3f coin = { centre.x - mx + marge, centre.y + my - marge - interligne * (float32)i, centre.z };
			const NkVec2f e = Projeter(vue, p, VersOeil(vue, coin));
			texte->DrawText(e, calc::kLignes[i], police, taillePx, 0xFFFFFFFF);
		}
	}

	uint64 LireEntier(const NkEntryState &state, const char *nom, uint64 defaut) {
		for (usize i = 0; i + 1 < state.args.Size(); ++i) {
			uint64 n = 0;
			if (state.args[i] == nom && state.args[i + 1].ToUInt64(n)) return n;
		}
		return defaut;
	}

}

int nkmain(const NkEntryState &state) {
	const uint64 imagesMax = LireEntier(state, "--images", 0);
	const uint64 distanceMm = LireEntier(state, "--distance", 750);

	NkWindowConfig cfg;
	cfg.title = "Panneau (oeil gauche)";
	cfg.width = 1280;
	cfg.height = 720;
	cfg.centered = true;
	cfg.vsync = true;
	NkWindow fenetre(cfg);
	if (!fenetre.IsValid()) return 1;

	nkxr::NkXrSessionDesc xd;
	xd.window = &fenetre;
	nkxr::NkXrApplyEnvOverrides(xd);
	nkxr::NkXrSession *session = nkxr::NkXrSession::Create(xd);
	if (session == nullptr) return 2;

	NkDeviceInitInfo devInit{};
	devInit.surface = fenetre.GetSurfaceDesc();
	devInit.width = fenetre.GetSize().x;
	devInit.height = fenetre.GetSize().y;
	NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
	if (device == nullptr) {
		nkxr::NkXrSession::Destroy(session);
		return 3;
	}
	NkRenderer *rEcran = NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
	if (rEcran == nullptr || !rEcran->Initialize()) {
		nkxr::NkXrSession::Destroy(session);
		NkDeviceFactory::Destroy(device);
		return 4;
	}

	const Panneau plein = { 0.f, 0.f, (float32)devInit.width, (float32)devInit.height };
	nkxr::NkXrView vues[nkxr::NK_XR_EYE_COUNT];
	NkVec3f centre = { 0.f, 0.f, 0.f };
	bool ancre = false, densiteEcrite = false;
	uint64 image = 0;
	bool tourne = true;
	while (tourne && fenetre.IsOpen()) {
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
		}
		nkxr::NkXrEvent xe;
		while (session->PollEvent(xe)) {
			if (xe.type == nkxr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED &&
				xe.state == nkxr::NkXrSessionState::NK_XR_STATE_READY)
				session->Begin();
		}
		if (!tourne) break;

		bool vuesOk = false;
		nkxr::NkXrFrameState fs;
		const bool xrImage = session->WaitFrame(fs);
		if (xrImage) {
			session->BeginFrame();
			const nkxr::NkXrSpace scene(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);
			vuesOk = session->LocateViews(scene, fs.predictedDisplayTime, vues);
		}
		if (vuesOk && !ancre) {
			centre = { vues[0].position.x, vues[0].position.y, vues[0].position.z - (float32)distanceMm / 1000.f };
			ancre = true;
		}
		if (vuesOk && !densiteEcrite) {
			const double champDeg = (vues[0].fov.angleRight - vues[0].fov.angleLeft) * 180.0 / calc::kPi;
			const double pixelsParDegre = (double)devInit.width / champDeg;
			calc::EcrireReponse(pixelsParDegre);
			std::printf("densite : %.1f pixels par degre, panneau de %d caracteres, distance %d mm\n", pixelsParDegre,
						calc::NombreDeCaracteres(), (int)distanceMm);
			const double h = calc::HauteurLettreMm(calc::kDistanceDepart);
			for (double d : { 750.0, 1500.0, 3000.0 }) {
				const double px = calc::PixelsDeLettre(h, d, pixelsParDegre);
				std::printf("a %d mm : lettre de %.1f mm, %.1f pixels, %s\n", (int)d, h, px, calc::Verdict(px));
			}
			densiteEcrite = true;
		}

		if (rEcran->BeginFrame()) {
			if (auto *r2d = rEcran->GetRender2D()) {
				r2d->FillRect({ 0.f, 0.f, plein.l, plein.h }, { 0.02f, 0.02f, 0.03f, 1.f });
				if (vuesOk && ancre) DessinerPanneau(rEcran, r2d, vues[0], plein, centre);
			}
			rEcran->Present();
			rEcran->EndFrame();
		}
		if (xrImage) {
			nkxr::NkXrFrameEndInfo fe;
			fe.displayTime = fs.predictedDisplayTime;
			session->EndFrame(fe);
		}
		++image;
		if (imagesMax != 0 && image >= imagesMax) tourne = false;
	}

	nkxr::NkXrSession::Destroy(session);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return 0;
}
