#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkKeyboardEvent.h"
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

static void ConfigureAppData(NkAppData &d) { d.appName = "Menu"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace calc {
	struct V3 {
		double x, y, z;
	};
	inline V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
	inline V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
	inline V3 operator*(V3 a, double k) { return { a.x * k, a.y * k, a.z * k }; }
	inline double Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
	inline V3 Cross(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
	inline V3 Unite(V3 a) {
		const double l = std::sqrt(Dot(a, a));
		return l > 1e-9 ? a * (1.0 / l) : a;
	}

	constexpr double kPi = 3.14159265358979;
	constexpr double kSeuil = 0.70;
	constexpr double kPaumeVersMenu = 0.10;
	constexpr double kLargeurMenu = 0.19, kHauteurMenu = 0.165;
	constexpr double kLargeurBouton = 0.17, kHauteurBouton = 0.035, kPas = 0.045;
	constexpr double kDistanceMenu = 0.35;

	double ProduitScalaire(V3 normalePaume, V3 avantTete) { return Dot(normalePaume, avantTete * -1.0); }

	bool MenuVisible(double produitScalaire) { return produitScalaire > kSeuil; }

	bool RayonPlan(V3 origine, V3 direction, V3 centre, V3 normale, V3 &impact) {
		const double d = Dot(direction, normale);
		if (std::fabs(d) < 1e-9) return false;
		const double t = Dot(centre - origine, normale) / d;
		if (t <= 0.0) return false;
		impact = origine + direction * t;
		return true;
	}

	int BoutonTouche(double u, double v) {
		for (int i = 0; i < 3; ++i) {
			const double vc = (1 - i) * kPas;
			if (std::fabs(u) <= kLargeurBouton * 0.5 && std::fabs(v - vc) <= kHauteurBouton * 0.5) return i;
		}
		return -1;
	}

	std::string Fr(double v, int decimales) {
		char tampon[64];
		std::snprintf(tampon, sizeof(tampon), "%.*f", decimales, v);
		std::string s = tampon;
		for (size_t i = 0; i < s.size(); ++i) if (s[i] == '.') s[i] = ',';
		return s;
	}

	void EcrireReponse() {
		FILE *f = std::fopen("reponse.txt", "w");
		if (f == nullptr) return;
		const double angleSeuil = std::acos(kSeuil) * 180.0 / kPi;
		const double angleBouton = std::atan(kHauteurBouton / kDistanceMenu) * 180.0 / kPi;
		std::fprintf(f, "Mon seuil de produit scalaire :\n");
		std::fprintf(f, "Le seuil est %s. Le produit scalaire de la normale de la paume et de l'inverse de la direction "
						"du regard vaut 1 quand la paume fait face au visage, et 0 quand elle est à 90 degrés. "
						"%s correspond à %s degrés d'écart : le menu s'ouvre quand la paume est tournée vers moi sans "
						"exiger un alignement parfait, et se range dès que le poignet descend. Un seuil trop bas "
						"laisserait le menu ouvert en permanence.\n\n",
					 Fr(kSeuil, 2).c_str(), Fr(kSeuil, 2).c_str(), Fr(angleSeuil, 0).c_str());
		std::fprintf(f, "Pourquoi j'emploie la pose de visee :\n");
		std::fprintf(f, "La pose de paume dit où la main tient la manette, la pose de visée dit dans quelle direction "
						"elle pointe. Un rayon parti de la paume part dans la direction où la main est tenue, pas dans "
						"celle où je crois viser : il tombe à côté des boutons. Je compose donc le menu sur la paume "
						"gauche et je lance le rayon depuis la visée de la main droite.\n\n");
		std::fprintf(f, "Ce que j'ai ajoute pour qu'on ne rate pas les boutons :\n");
		std::fprintf(f, "Les boutons font %s m sur %s m et le menu est à %s m de l'oeil : un bouton occupe %s degrés de "
						"haut. Une cible d'écran de 0,5 degré est la référence de l'exercice 4, ce bouton en fait %s fois "
						"plus. Le rayon est dessiné en trait, le bouton visé change de couleur, et une vibration de "
						"0,04 s part dès que le rayon entre sur un bouton.\n",
					 Fr(kLargeurBouton, 2).c_str(), Fr(kHauteurBouton, 3).c_str(), Fr(kDistanceMenu, 2).c_str(),
					 Fr(angleBouton, 1).c_str(), Fr(angleBouton / 0.5, 0).c_str());
		std::fclose(f);
	}
}

namespace {

	struct Panneau {
		float32 x, y, l, h;
	};

	constexpr float32 kProche = 0.05f;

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

	bool ProjeterMonde(const nkxr::NkXrView &vue, const Panneau &p, const NkVec3f &monde, NkVec2f &ecran) {
		const NkVec3f local = VersOeil(vue, monde);
		if (local.z > -kProche) return false;
		ecran = Projeter(vue, p, local);
		return true;
	}

	calc::V3 EnV3(const NkVec3f &v) { return { v.x, v.y, v.z }; }
	NkVec3f EnVec(const calc::V3 &v) { return { (float32)v.x, (float32)v.y, (float32)v.z }; }

	void Quad(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p, const calc::V3 &c, const calc::V3 &droite,
			  const calc::V3 &haut, double demiL, double demiH, const NkVec4f &couleur) {
		NkVec2f e[4];
		const double sx[4] = { -1, 1, 1, -1 }, sy[4] = { 1, 1, -1, -1 };
		for (int i = 0; i < 4; ++i) {
			const calc::V3 m = c + droite * (sx[i] * demiL) + haut * (sy[i] * demiH);
			if (!ProjeterMonde(vue, p, EnVec(m), e[i])) return;
		}
		r2d->FillTriangle(e[0], e[1], e[2], couleur);
		r2d->FillTriangle(e[0], e[2], e[3], couleur);
	}

	uint64 LireImages(const NkEntryState &state) {
		for (usize i = 0; i + 1 < state.args.Size(); ++i) {
			uint64 n = 0;
			if (state.args[i] == "--images" && state.args[i + 1].ToUInt64(n)) return n;
		}
		return 0;
	}

	NkQuatf Rotation(float32 rad, float32 x, float32 y, float32 z) {
		return NkQuatf(math::NkAngle::FromRad(rad), NkVec3f(x, y, z));
	}

}

int nkmain(const NkEntryState &state) {
	const uint64 imagesMax = LireImages(state);
	calc::EcrireReponse();

	NkWindowConfig cfg;
	cfg.title = "Menu au poignet";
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

	nkxr::NkXrActionSet actions;
	const auto visee = actions.CreateAction({ "viser", nkxr::NkXrActionType::NK_XR_ACTION_POSE,
											  nkxr::NkXrActionUsage::NK_XR_USAGE_AIM_POSE });
	const auto paume = actions.CreateAction({ "paume", nkxr::NkXrActionType::NK_XR_ACTION_POSE,
											  nkxr::NkXrActionUsage::NK_XR_USAGE_GRIP_POSE_LEFT });
	const auto vibrer = actions.CreateAction({ "vibrer", nkxr::NkXrActionType::NK_XR_ACTION_HAPTIC,
											   nkxr::NkXrActionUsage::NK_XR_USAGE_HAPTIC });
	session->AttachActionSet(actions);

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

	const char *backend = std::getenv("NK_XR_BACKEND");
	const bool simule = !(backend != nullptr && std::strcmp(backend, "openxr") == 0);
	float32 poignet = 0.f;
	float32 lacetVisee = 0.72f, tangageVisee = 0.30f;

	const Panneau plein = { 0.f, 0.f, (float32)devInit.width, (float32)devInit.height };
	const NkVec4f blanc = { 0.95f, 0.95f, 0.95f, 1.f };
	nkxr::NkXrView vues[nkxr::NK_XR_EYE_COUNT];
	int boutonPrecedent = -1, eclat = 0;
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
		nkxr::NkXrPose poseVisee, posePaume;
		bool mainsOk = false;
		nkxr::NkXrFrameState fs;
		const bool xrImage = session->WaitFrame(fs);
		if (xrImage) {
			session->BeginFrame();
			const nkxr::NkXrSpace scene(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);
			vuesOk = session->LocateViews(scene, fs.predictedDisplayTime, vues);
			session->SyncActions();
			mainsOk = session->LocateActionPose(visee, scene, fs.predictedDisplayTime, poseVisee) &&
					  session->LocateActionPose(paume, scene, fs.predictedDisplayTime, posePaume);
		}

		if (simule) {
			const bool r = NkInput.IsKeyDown(NkKey::NK_R);
			poignet += ((r ? -1.5707963f : 0.f) - poignet) * 0.15f;
			if (NkInput.IsKeyDown(NkKey::NK_LEFT)) lacetVisee += 0.01f;
			if (NkInput.IsKeyDown(NkKey::NK_RIGHT)) lacetVisee -= 0.01f;
			if (NkInput.IsKeyDown(NkKey::NK_UP)) tangageVisee += 0.01f;
			if (NkInput.IsKeyDown(NkKey::NK_DOWN)) tangageVisee -= 0.01f;
			nkxr::NkXrPose ajustPaume;
			ajustPaume.position = { 0.08f, 0.22f, -0.20f };
			ajustPaume.orientation = Rotation(poignet, 1.f, 0.f, 0.f);
			posePaume = posePaume * ajustPaume;
			nkxr::NkXrPose ajustVisee;
			ajustVisee.position = { -0.06f, 0.07f, 0.30f };
			ajustVisee.orientation = Rotation(lacetVisee, 0.f, 1.f, 0.f) * Rotation(tangageVisee, 1.f, 0.f, 0.f);
			poseVisee = poseVisee * ajustVisee;
		}

		if (rEcran->BeginFrame()) {
			if (auto *r2d = rEcran->GetRender2D()) {
				r2d->FillRect({ 0.f, 0.f, plein.l, plein.h }, { 0.02f, 0.02f, 0.03f, 1.f });
				if (vuesOk && mainsOk) {
					const nkxr::NkXrView &oeil = vues[0];
					const calc::V3 avantTete = EnV3(oeil.orientation * NkVec3f(0.f, 0.f, -1.f));
					const calc::V3 normale = EnV3(posePaume.orientation * NkVec3f(0.f, -1.f, 0.f));
					const double ps = calc::ProduitScalaire(normale, avantTete);
					const bool visible = calc::MenuVisible(ps);

					const calc::V3 origine = EnV3(poseVisee.position);
					const calc::V3 direction = EnV3(poseVisee.orientation * NkVec3f(0.f, 0.f, -1.f));
					calc::V3 fin = origine + direction * 0.8;

					int bouton = -1;
					if (visible) {
						const calc::V3 centre = EnV3(posePaume.position) + normale * calc::kPaumeVersMenu;
						const calc::V3 droite = calc::Unite(calc::Cross({ 0.0, 1.0, 0.0 }, normale));
						const calc::V3 haut = calc::Cross(normale, droite);
						calc::V3 impact{};
						if (calc::RayonPlan(origine, direction, centre, normale, impact)) {
							fin = impact;
							const calc::V3 rel = impact - centre;
							bouton = calc::BoutonTouche(calc::Dot(rel, droite), calc::Dot(rel, haut));
						}
						Quad(r2d, oeil, plein, centre, droite, haut, calc::kLargeurMenu * 0.5, calc::kHauteurMenu * 0.5,
							 { 0.10f, 0.13f, 0.20f, 1.f });
						const char *noms[3] = { "Reprendre", "Options", "Quitter" };
						NkTextRenderer *texte = rEcran->GetTextRenderer();
						for (int i = 0; i < 3; ++i) {
							const calc::V3 cb = centre + haut * ((1 - i) * calc::kPas);
							const NkVec4f couleur = (i == bouton) ? NkVec4f{ 0.95f, 0.60f, 0.20f, 1.f }
																  : NkVec4f{ 0.25f, 0.32f, 0.48f, 1.f };
							Quad(r2d, oeil, plein, cb, droite, haut, calc::kLargeurBouton * 0.5, calc::kHauteurBouton * 0.5,
								 couleur);
							NkVec2f e;
							if (ProjeterMonde(oeil, plein, EnVec(cb + droite * -0.06 + haut * 0.008), e))
								texte->DrawText(e, noms[i], texte->GetDefaultFont(), 18.f, 0xFFFFFFFF);
						}
					}
					if (bouton >= 0 && bouton != boutonPrecedent) {
						session->ApplyHaptic(vibrer, 0.5f, 0.04f);
						eclat = 8;
					}
					boutonPrecedent = bouton;

					NkVec2f a, b;
					if (ProjeterMonde(oeil, plein, EnVec(origine), a) && ProjeterMonde(oeil, plein, EnVec(fin), b)) {
						r2d->DrawLine(a, b, eclat > 0 ? NkVec4f{ 1.f, 0.9f, 0.3f, 1.f } : blanc, 2.f);
						r2d->FillCircle(b, 4.f, { 1.f, 0.6f, 0.2f, 1.f });
					}
					if (eclat > 0) --eclat;

					char ligne[128];
					std::snprintf(ligne, sizeof(ligne), "produit scalaire %.2f, seuil %.2f : menu %s", ps, calc::kSeuil,
								  visible ? "ouvert" : "range");
					NkTextRenderer *texte = rEcran->GetTextRenderer();
					texte->DrawText({ 20.f, 20.f }, ligne, texte->GetDefaultFont(), 20.f, 0xFFFFFFFF);
					if (simule)
						texte->DrawText({ 20.f, 50.f }, "R : tourner le poignet   fleches : viser", texte->GetDefaultFont(),
										16.f, 0xFFAAAAAA);
				}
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
