#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKLogger/NkLog.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Text/NkTextRenderer.h"

#include "NKAudio/NkAudio.h"
#include "NKXR/NKXR.h"

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "Auditeur"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace calc {
	struct V3 {
		double x, y, z;
	};
	inline V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }

	constexpr double kPi = 3.14159265358979;
	constexpr V3 kSource = { 1.5, 1.7, 0.0 };
	constexpr double kMurX = 0.75;

	struct Gains {
		long gauche, droite;
	};

	V3 PositionAuditeur(V3 decalage, V3 tete) { return decalage + tete; }

	Gains GainsPanoramique(V3 source, V3 ecoute, V3 avant, V3 haut) {
		float dx = (float)(source.x - ecoute.x), dy = (float)(source.y - ecoute.y), dz = (float)(source.z - ecoute.z);
		const float distance = std::sqrt(dx * dx + dy * dy + dz * dz);
		float att = 1.0f;
		if (distance >= 1.0f) att = distance > 100.0f ? 0.0f : 1.0f / (1.0f + (distance - 1.0f));
		const float fx = (float)avant.x, fy = (float)avant.y, fz = (float)avant.z;
		const float ux = (float)haut.x, uy = (float)haut.y, uz = (float)haut.z;
		if (distance < 0.001f) return { std::lround(att * 1000.0f), std::lround(att * 1000.0f) };
		const float inv = 1.0f / distance;
		dx *= inv;
		dy *= inv;
		dz *= inv;
		float rx = fy * uz - fz * uy, ry = fz * ux - fx * uz, rz = fx * uy - fy * ux;
		const float rl = std::sqrt(rx * rx + ry * ry + rz * rz);
		if (rl > 0.001f) {
			rx /= rl;
			ry /= rl;
			rz /= rl;
		}
		const float dotDroite = dx * rx + dy * ry + dz * rz;
		const float dotAvant = dx * fx + dy * fy + dz * fz;
		const float azimut = std::atan2(dotDroite, dotAvant);
		float pan = azimut / (3.14159265f * 0.5f);
		if (pan > 1.0f) pan = 1.0f;
		if (pan < -1.0f) pan = -1.0f;
		const float rad = (pan + 1.0f) * 0.125f * 6.28318530718f;
		return { std::lround(att * std::cos(rad) * 1000.0f), std::lround(att * std::sin(rad) * 1000.0f) };
	}

	bool RayonBloque(V3 s, V3 p) {
		if (!((s.x - kMurX) * (p.x - kMurX) < 0.0)) return false;
		const double t = (kMurX - s.x) / (p.x - s.x);
		const double z = s.z + t * (p.z - s.z), y = s.y + t * (p.y - s.y);
		if (z < -4.0 || z > 4.0 || y < 0.0 || y > 2.5) return false;
		const bool dansLaPorte = z >= 0.0 && z <= 0.9 && y <= 2.0;
		return !dansLaPorte;
	}

	int RayonsBloques(V3 source, V3 ecoute) {
		int n = 0;
		if (RayonBloque(source, ecoute)) ++n;
		if (RayonBloque(source, ecoute + V3{ 0.0, 0.2, 0.0 })) ++n;
		if (RayonBloque(source, ecoute + V3{ 0.0, 0.0, 0.2 })) ++n;
		return n;
	}

	std::string Fr(double v, int decimales) {
		char tampon[64];
		std::snprintf(tampon, sizeof(tampon), "%.*f", decimales, v);
		std::string s = tampon;
		for (size_t i = 0; i < s.size(); ++i) if (s[i] == '.') s[i] = ',';
		return s;
	}

	Gains GainsAuLacet(V3 decalage, double lacetDeg, bool avecOrientation) {
		const double a = lacetDeg * kPi / 180.0;
		const V3 tete = { 0.0, 1.7, 0.0 };
		V3 avant = { -std::sin(a), 0.0, -std::cos(a) };
		if (!avecOrientation) avant = { 0.0, 0.0, -1.0 };
		return GainsPanoramique(kSource, PositionAuditeur(decalage, tete), avant, { 0.0, 1.0, 0.0 });
	}

	void EcrireFichiers(V3 decalage) {
		Gains lignes[8];
		FILE *pan = std::fopen("panoramique.txt", "w");
		for (int i = 0; i < 8; ++i) {
			lignes[i] = GainsAuLacet(decalage, 45.0 * i, true);
			if (pan != nullptr)
				std::fprintf(pan, "lacet : %d, gauche : %ld, droite : %ld\n", 45 * i, lignes[i].gauche, lignes[i].droite);
		}
		if (pan != nullptr) std::fclose(pan);

		const double zs[6] = { -1.0, -0.15, 0.3, 1.0, 1.75, 2.2 };
		FILE *occ = std::fopen("occlusion.txt", "w");
		for (int i = 0; i < 6; ++i) {
			const V3 ecoute = PositionAuditeur(decalage, { 0.0, 1.7, zs[i] });
			const int bloques = RayonsBloques(kSource, ecoute);
			const int occlusion = bloques * 1000 / 3;
			const int volume = 1000 * (1000 - occlusion) / 1000;
			if (occ != nullptr)
				std::fprintf(occ, "position : %d, bloques : %d, occlusion : %d, volume : %d\n", i + 1, bloques, occlusion, volume);
			std::printf("position %d : %d rayons bloques, occlusion %d, volume %d\n", i + 1, bloques, occlusion, volume);
		}
		if (occ != nullptr) std::fclose(occ);

		std::printf("sans orientation :\n");
		for (int i = 0; i < 8; ++i) {
			const Gains g = GainsAuLacet(decalage, 45.0 * i, false);
			std::printf("lacet : %d, gauche : %ld, droite : %ld\n", 45 * i, g.gauche, g.droite);
		}
		const Gains fixe = GainsAuLacet(decalage, 0.0, false);

		const Gains g90 = lignes[2], g270 = lignes[6];
		const double occ666 = 666.0 / 1000.0;
		FILE *f = std::fopen("reponse.txt", "w");
		if (f == nullptr) return;
		std::fprintf(f, "Ce qui se passe a 90 et a 270 degres :\n");
		std::fprintf(f, "La source est à 1,50 m sur la droite. À 90 degrés la tête a tourné vers la gauche : la source est "
						"derrière elle. À 270 degrés la tête regarde vers la droite : la source est devant. Deux oreilles "
						"ne mesurent que la différence entre le côté gauche et le côté droit, et une source devant et une "
						"source derrière, sur le même axe, donnent la même différence. C'est le cône de confusion, et c'est "
						"pourquoi ces deux positions se ressemblent à l'oreille. Mes relevés : à 270 degrés gauche %ld et "
						"droite %ld, à 90 degrés gauche %ld et droite %ld.",
					 g270.gauche, g270.droite, g90.gauche, g90.droite);
		if (std::labs(g90.gauche - g90.droite) > 100) {
			std::fprintf(f, " Les deux lignes ne se ressemblent pas, et le défaut vient de la formule du moteur : elle borne "
							"l'azimut à plus ou moins 90 degrés, donc une source derrière est collée contre une oreille au lieu "
							"d'être au centre. À 90 degrés pile la source est derrière, à une erreur d'arrondi près, et "
							"ce reste d'arrondi décide à lui seul de l'oreille.");
		}
		std::fprintf(f, "\n\n");
		std::fprintf(f, "Ce que le passe-bas ajoute au volume :\n");
		std::fprintf(f, "Le volume ne dit qu'une partie de l'occlusion. Le moteur fait deux choses à une source occluse : "
						"il multiplie le volume par 1 moins 0,7 fois l'occlusion, et un filtre passe-bas ramène la fréquence "
						"de coupure à 1 moins 0,9 fois l'occlusion de la moitié de la fréquence d'échantillonnage. Pour une "
						"occlusion de 666 millièmes, le volume est multiplié par %s et la coupure tombe à %s %% de cette "
						"moitié. Le filtre retire les aigus : un mur n'ajoute pas seulement un son plus faible, il étouffe "
						"le son, ce qu'une baisse de volume seule ne reproduit pas. La colonne volume de mon fichier suit la "
						"formule de l'exercice, 1000 moins l'occlusion ; le moteur est moins sévère, à occlusion totale il "
						"garde 30 %% du volume.\n\n",
					 Fr(1.0 - 0.7 * occ666, 2).c_str(), Fr((1.0 - 0.9 * occ666) * 100.0, 0).c_str());
		std::fprintf(f, "Ce que j'entends si j'oublie l'orientation :\n");
		std::fprintf(f, "Sans l'avant et le haut posés à chaque image, l'auditeur garde l'avant du départ. Mes huit lignes "
						"deviennent identiques : gauche %ld et droite %ld à chaque lacet, comme le montre la seconde table que le programme imprime "
						"à chaque lancement. La source reste à droite alors que la tête tourne : le son ne suit plus la tête.\n",
					 fixe.gauche, fixe.droite);
		std::fclose(f);
	}
}

namespace {

	struct Panneau {
		float32 x, y, l, h;
	};

	uint64 LireImages(const NkEntryState &state) {
		for (usize i = 0; i + 1 < state.args.Size(); ++i) {
			uint64 n = 0;
			if (state.args[i] == "--images" && state.args[i + 1].ToUInt64(n)) return n;
		}
		return 0;
	}

	bool Option(const NkEntryState &state, const char *nom) {
		for (usize i = 0; i < state.args.Size(); ++i)
			if (state.args[i] == nom) return true;
		return false;
	}

	NkVec2f Plan(const Panneau &p, double x, double z) {
		return { p.l * 0.5f + (float32)(x - calc::kSource.x) * 100.f, p.h * 0.5f + (float32)(z - calc::kSource.z) * 100.f };
	}

}

int nkmain(const NkEntryState &state) {
	const uint64 imagesMax = LireImages(state);
	const bool sansOrientation = Option(state, "--sans-orientation");
	const calc::V3 decalageMonde = { 0.0, 0.0, 0.0 };
	calc::EcrireFichiers(decalageMonde);
	if (Option(state, "--banc")) return 0;

	NkWindowConfig cfg;
	cfg.title = "Auditeur (plan vu de dessus)";
	cfg.width = 960;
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

	audio::AudioEngine &moteur = audio::AudioEngine::Instance();
	const bool audioOk = moteur.Initialize();
	audio::AudioSample bruit = audio::AudioGenerator::GenerateNoise(2.0f, audio::WaveformType::NOISE_PINK);
	audio::VoiceParams vp;
	vp.looping = true;
	vp.source3d.positional = true;
	vp.source3d.position[0] = (float32)calc::kSource.x;
	vp.source3d.position[1] = (float32)calc::kSource.y;
	vp.source3d.position[2] = (float32)calc::kSource.z;
	vp.source3d.minDistance = 1.0f;
	vp.source3d.maxDistance = 100.0f;
	audio::AudioHandle voix = audioOk ? moteur.Play(bruit, vp) : audio::AudioHandle{};

	const Panneau plein = { 0.f, 0.f, (float32)devInit.width, (float32)devInit.height };
	nkxr::NkXrView vues[nkxr::NK_XR_EYE_COUNT];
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

		int bloques = 0;
		calc::V3 ecoute = { 0.0, 1.7, 0.0 };
		if (vuesOk) {
			const NkVec3f milieu = (vues[0].position + vues[1].position) * 0.5f;
			ecoute = calc::PositionAuditeur(decalageMonde, { milieu.x, milieu.y, milieu.z });
			bloques = calc::RayonsBloques(calc::kSource, ecoute);
			if (audioOk) {
				moteur.SetListenerPosition((float32)ecoute.x, (float32)ecoute.y, (float32)ecoute.z);
				if (!sansOrientation) {
					const NkVec3f avant = vues[0].orientation * NkVec3f(0.f, 0.f, -1.f);
					const NkVec3f haut = vues[0].orientation * NkVec3f(0.f, 1.f, 0.f);
					moteur.SetListenerOrientation(avant.x, avant.y, avant.z, haut.x, haut.y, haut.z);
				}
				moteur.SetSourceOcclusion(voix, (float32)(bloques * 1000 / 3) / 1000.f);
			}
		}

		if (rEcran->BeginFrame()) {
			if (auto *r2d = rEcran->GetRender2D()) {
				r2d->FillRect({ 0.f, 0.f, plein.l, plein.h }, { 0.04f, 0.05f, 0.08f, 1.f });
				const NkVec4f mur = { 0.8f, 0.8f, 0.85f, 1.f };
				r2d->DrawLine(Plan(plein, calc::kMurX, -3.5), Plan(plein, calc::kMurX, 0.0), mur, 6.f);
				r2d->DrawLine(Plan(plein, calc::kMurX, 0.9), Plan(plein, calc::kMurX, 3.5), mur, 6.f);
				const calc::V3 pts[3] = { ecoute, ecoute + calc::V3{ 0.0, 0.2, 0.0 }, ecoute + calc::V3{ 0.0, 0.0, 0.2 } };
				for (const calc::V3 &p : pts) {
					const NkVec4f c = calc::RayonBloque(calc::kSource, p) ? NkVec4f{ 0.9f, 0.25f, 0.2f, 1.f }
																		  : NkVec4f{ 0.3f, 0.85f, 0.4f, 1.f };
					r2d->DrawLine(Plan(plein, calc::kSource.x, calc::kSource.z), Plan(plein, p.x, p.z), c, 2.f);
				}
				r2d->FillCircle(Plan(plein, calc::kSource.x, calc::kSource.z), 8.f, { 1.f, 0.85f, 0.2f, 1.f });
				r2d->FillCircle(Plan(plein, ecoute.x, ecoute.z), 8.f, { 0.4f, 0.7f, 1.f, 1.f });
				char ligne[96];
				std::snprintf(ligne, sizeof(ligne), "rayons bloques : %d sur 3, occlusion %d", bloques, bloques * 1000 / 3);
				NkTextRenderer *texte = rEcran->GetTextRenderer();
				texte->DrawText({ 20.f, 20.f }, ligne, texte->GetDefaultFont(), 20.f, 0xFFFFFFFF);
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

	if (audioOk) moteur.Shutdown();
	nkxr::NkXrSession::Destroy(session);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return 0;
}
