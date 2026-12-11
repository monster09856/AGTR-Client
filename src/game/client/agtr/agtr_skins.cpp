#include <filesystem>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <cstring>
#include <cstdio>
#include <cmath>
#include <climits>
#include <cctype>
#include <fstream>
#include "hud.h"
#include "cl_util.h"
#include "const.h"
#include "cl_entity.h"
#include "com_model.h"
#include "r_studioint.h"
#include "convar.h"
#include "agtr_skins.h"

extern engine_studio_api_t IEngineStudio;

// Not: eski "agtr_skinpack" (varsayilan bos) yerine yeni ad; boylece herkeste AGTR paketi varsayilan acik gelir
ConVar agtr_skin("agtr_skin", "AGTR_Turuncu", FCVAR_BHL_ARCHIVE, "Silah skin paketi (models/agtr_skins/<paket>/ klasoru, 0 = kapali)");
ConVar agtr_skin_pmodels("agtr_skin_pmodels", "1", FCVAR_BHL_ARCHIVE, "Skin paketini diger oyunculardaki silahlara (p_ modeller) da uygula");
ConVar agtr_vm_glow("agtr_vm_glow", "0", FCVAR_BHL_ARCHIVE, "Elindeki silaha renkli parlama efekti");
ConVar agtr_vm_glow_color("agtr_vm_glow_color", "255 120 0", FCVAR_BHL_ARCHIVE, "Silah parlama rengi 'R G B'");
ConVar agtr_vm_glow_size("agtr_vm_glow_size", "6", FCVAR_BHL_ARCHIVE, "Silah parlama kalinligi (1-30)");

namespace
{
std::string s_CachedPack;
std::unordered_map<std::string, model_t *> s_Cache; // orijinal ad -> yeni model (nullptr = pakette yok)
bool s_bGlowApplied = false;

std::vector<std::filesystem::path> SearchRoots()
{
	std::vector<std::filesystem::path> roots;
	const char *gd = gEngfuncs.pfnGetGameDirectory();
	std::string g = gd ? gd : "valve";
	roots.emplace_back(std::filesystem::u8path(g));
	roots.emplace_back(std::filesystem::u8path(g + "_addon"));
	roots.emplace_back(std::filesystem::u8path(g + "_downloads"));
	if (g != "valve")
	{
		roots.emplace_back("valve");
		roots.emplace_back("valve_addon");
	}
	return roots;
}

bool PackFileExists(const std::string &relPath)
{
	std::error_code ec;
	for (auto &r : SearchRoots())
	{
		if (std::filesystem::exists(r / std::filesystem::u8path(relPath), ec))
			return true;
	}
	return false;
}

bool IsSafePackName(const char *s)
{
	if (!s || !*s)
		return false;
	for (; *s; s++)
	{
		if (*s == '/' || *s == '\\' || *s == ':' || (*s == '.' && s[1] == '.'))
			return false;
	}
	return true;
}
}

model_t *AGTR_Skin_Replace(model_t *orig)
{
	if (!orig || !orig->name[0])
		return orig;

	const char *pack = agtr_skin.GetString();
	if (!IsSafePackName(pack) || !strcmp(pack, "0"))
		return orig;

	// AGTR paketleri oyuncunun kendi HL modellerinden uretilir: ilk kullanimda olustur
	static bool s_bTriedGenerate = false;
	if (!s_bTriedGenerate && !strncmp(pack, "AGTR_", 5))
	{
		s_bTriedGenerate = true;
		AGTR_Skin_GenerateAgtrPacks(false);
	}

	if (s_CachedPack != pack)
	{
		s_Cache.clear();
		s_CachedPack = pack;
	}

	// sadece models/v_*.mdl ve models/p_*.mdl
	const char *base = strrchr(orig->name, '/');
	base = base ? base + 1 : orig->name;
	bool isV = !strncmp(base, "v_", 2);
	bool isP = !strncmp(base, "p_", 2);
	if (!isV && !(isP && agtr_skin_pmodels.GetBool()))
		return orig;

	auto it = s_Cache.find(orig->name);
	if (it != s_Cache.end())
		return it->second ? it->second : orig;

	model_t *repl = nullptr;
	std::string rel = std::string("models/agtr_skins/") + pack + "/" + base;
	if (PackFileExists(rel))
	{
		repl = IEngineStudio.Mod_ForName(rel.c_str(), 0);
		if (repl && repl->type != mod_studio)
			repl = nullptr;
	}
	s_Cache[orig->name] = repl;
	return repl ? repl : orig;
}

void AGTR_Skin_ApplyViewModelFx(cl_entity_t *vm)
{
	if (!vm)
		return;

	if (agtr_vm_glow.GetBool())
	{
		int r = 255, g = 120, b = 0;
		sscanf(agtr_vm_glow_color.GetString(), "%d %d %d", &r, &g, &b);
		int size = std::clamp(agtr_vm_glow_size.GetInt(), 1, 30);
		vm->curstate.renderfx = kRenderFxGlowShell;
		vm->curstate.rendercolor.r = (byte)std::clamp(r, 0, 255);
		vm->curstate.rendercolor.g = (byte)std::clamp(g, 0, 255);
		vm->curstate.rendercolor.b = (byte)std::clamp(b, 0, 255);
		vm->curstate.renderamt = size;
		s_bGlowApplied = true;
	}
	else if (s_bGlowApplied)
	{
		vm->curstate.renderfx = kRenderFxNone;
		vm->curstate.renderamt = 0;
		s_bGlowApplied = false;
	}
}


//-----------------------------------------------------------------------------
// AGTR damgali renk paketleri
// Oyuncunun kendi Half-Life silah modellerinin dokulari yeniden renklendirilir
// ve buyuk yuzeylere "AGTR" yazisi basilir. Hicbir model dagitilmaz; dosyalar
// oyuncunun bilgisayarinda, kendi oyun dosyalarindan uretilir.
//-----------------------------------------------------------------------------
namespace
{
struct SkinTheme
{
	const char *folder;
	float body[3];
	float chrome[3];
	unsigned char stamp[3];
};

const SkinTheme s_Themes[] = {
	{ "AGTR_Turuncu", { 0.40f, 0.37f, 0.36f }, { 1.0f, 0.50f, 0.10f }, { 255, 120, 0 } },
	{ "AGTR_Altin", { 1.25f, 0.95f, 0.35f }, { 1.3f, 1.05f, 0.40f }, { 255, 255, 255 } },
	{ "AGTR_Buz", { 0.55f, 0.75f, 0.95f }, { 0.60f, 0.85f, 1.0f }, { 255, 255, 255 } },
	{ "AGTR_Kizil", { 0.75f, 0.12f, 0.10f }, { 1.0f, 0.25f, 0.20f }, { 255, 210, 60 } },
	{ "AGTR_Gece", { 0.20f, 0.20f, 0.24f }, { 0.45f, 0.45f, 0.55f }, { 255, 120, 0 } },
};

const char *s_Weapons[] = {
	"crowbar", "9mmhandgun", "357", "9mmAR", "shotgun", "crossbow", "rpg", "gauss",
	"egon", "grenade", "satchel", "satchel_radio", "tripmine"
};

const char *s_HandKeys[] = { "glove", "sleeve", "knuckle", "handpak", "forearm", "cuff", "hand_", "player_" };

const char *s_Font[4][7] = {
	{ "01110", "10001", "10001", "11111", "10001", "10001", "10001" }, // A
	{ "01110", "10001", "10000", "10111", "10001", "10001", "01111" }, // G
	{ "11111", "00100", "00100", "00100", "00100", "00100", "00100" }, // T
	{ "11110", "10001", "10001", "11110", "10100", "10010", "10001" }, // R
};

inline int Clamp255(float v)
{
	return v < 0 ? 0 : (v > 255 ? 255 : (int)v);
}

bool IsHandTexture(const char *name)
{
	char low[64];
	size_t i = 0;
	for (; name[i] && i < sizeof(low) - 1; i++)
		low[i] = (char)tolower((unsigned char)name[i]);
	low[i] = 0;
	for (const char *k : s_HandKeys)
		if (strstr(low, k))
			return true;
	return false;
}

void TintPalette(unsigned char *pal, const float *mult, float keep)
{
	for (int i = 0; i < 256; i++)
	{
		unsigned char *c = pal + i * 3;
		float L = (0.3f * c[0] + 0.59f * c[1] + 0.11f * c[2]) * 1.25f;
		for (int k = 0; k < 3; k++)
			c[k] = (unsigned char)Clamp255(c[k] * keep + L * mult[k] * (1.0f - keep));
	}
}

int NearestColor(const unsigned char *pal, const unsigned char *c, int ex1, int ex2)
{
	int best = 0;
	long bd = LONG_MAX;
	for (int i = 0; i < 256; i++)
	{
		if (i == ex1 || i == ex2)
			continue;
		long d = 0;
		for (int k = 0; k < 3; k++)
		{
			long t = (long)pal[i * 3 + k] - c[k];
			d += t * t;
		}
		if (d < bd)
		{
			bd = d;
			best = i;
		}
	}
	return best;
}

void StampAgtr(unsigned char *pix, int w, int h, unsigned char *pal, const unsigned char *color, bool masked)
{
	// Damga icin en az kullanilan 2 palet girisini bosalt
	int hist[256] = {};
	for (int i = 0; i < w * h; i++)
		hist[pix[i]]++;
	int a = -1, b = -1;
	for (int i = 0; i < 256; i++)
	{
		if (masked && i == 255)
			continue;
		if (a < 0 || hist[i] < hist[a])
		{
			b = a;
			a = i;
		}
		else if (b < 0 || hist[i] < hist[b])
			b = i;
	}
	if (a < 0 || b < 0)
		return;

	int ra = NearestColor(pal, pal + a * 3, a, b);
	int rb = NearestColor(pal, pal + b * 3, a, b);
	for (int i = 0; i < w * h; i++)
	{
		if (pix[i] == a)
			pix[i] = (unsigned char)ra;
		else if (pix[i] == b)
			pix[i] = (unsigned char)rb;
	}
	memcpy(pal + a * 3, color, 3);
	pal[b * 3] = pal[b * 3 + 1] = pal[b * 3 + 2] = 15;

	const int gw = 6, tw = 4 * gw - 1;
	int s = std::min((w * 55 / 100) / tw, (h * 40 / 100) / 7);
	if (s < 1)
		return;
	int x0 = (w - tw * s) / 2, y0 = (h - 7 * s) / 2;

	for (int pass = 0; pass < 2; pass++)
	{
		for (int ci = 0; ci < 4; ci++)
			for (int gy = 0; gy < 7; gy++)
				for (int gx = 0; gx < 5; gx++)
				{
					if (s_Font[ci][gy][gx] != '1')
						continue;
					for (int yy = 0; yy < s; yy++)
						for (int xx = 0; xx < s; xx++)
						{
							int X = x0 + (ci * gw + gx) * s + xx;
							int Y = y0 + gy * s + yy;
							if (pass == 0)
							{
								for (int dy = -1; dy <= 1; dy++)
									for (int dx = -1; dx <= 1; dx++)
										if (X + dx >= 0 && X + dx < w && Y + dy >= 0 && Y + dy < h)
											pix[(Y + dy) * w + X + dx] = (unsigned char)b;
							}
							else if (X >= 0 && X < w && Y >= 0 && Y < h)
								pix[Y * w + X] = (unsigned char)a;
						}
				}
	}
}

// 0 = basarisiz
bool RecolorModel(std::vector<unsigned char> &d, const SkinTheme &T)
{
	const size_t len = d.size();
	if (len < 244 || memcmp(d.data(), "IDST", 4) != 0)
		return false;
	int ver, numtex, texidx;
	memcpy(&ver, &d[4], 4);
	memcpy(&numtex, &d[180], 4);
	memcpy(&texidx, &d[184], 4);
	if (ver != 10 || numtex <= 0 || numtex > 100 || texidx <= 0 || (size_t)texidx + (size_t)numtex * 80 > len)
		return false;

	struct Tex
	{
		char name[64];
		int flags, w, h, idx;
	};
	std::vector<Tex> texs(numtex);
	for (int i = 0; i < numtex; i++)
	{
		memcpy(&texs[i], &d[texidx + i * 80], 80);
		texs[i].name[63] = 0;
		Tex &t = texs[i];
		if (t.w <= 0 || t.h <= 0 || t.w > 2048 || t.h > 2048 || t.idx <= 0 || (size_t)t.idx + (size_t)t.w * t.h + 768 > len)
			return false;
	}

	// damga hedefi: el ve krom disi en buyuk doku
	int target = -1;
	for (int i = 0; i < numtex; i++)
	{
		if (IsHandTexture(texs[i].name) || (texs[i].flags & 2))
			continue;
		if (target < 0 || texs[i].w * texs[i].h > texs[target].w * texs[target].h)
			target = i;
	}

	for (int i = 0; i < numtex; i++)
	{
		Tex &t = texs[i];
		if (IsHandTexture(t.name))
			continue;
		unsigned char *pix = &d[t.idx];
		unsigned char *pal = pix + t.w * t.h;
		bool chrome = (t.flags & 2) != 0;
		bool masked = (t.flags & 0x40) != 0;
		unsigned char maskColor[3] = { pal[765], pal[766], pal[767] };

		TintPalette(pal, chrome ? T.chrome : T.body, chrome ? 0.15f : 0.25f);
		if (masked)
			memcpy(pal + 765, maskColor, 3);

		if (i == target && t.w * t.h >= 2000)
			StampAgtr(pix, t.w, t.h, pal, T.stamp, masked);
	}
	return true;
}

bool WriteFileBin(const std::filesystem::path &p, const std::vector<unsigned char> &d)
{
	std::error_code ec;
	std::filesystem::create_directories(p.parent_path(), ec);
	std::ofstream f(p, std::ios::binary | std::ios::trunc);
	if (!f)
		return false;
	f.write((const char *)d.data(), d.size());
	return (bool)f;
}
}

int AGTR_Skin_GenerateAgtrPacks(bool force)
{
	const char *gd = gEngfuncs.pfnGetGameDirectory();
	std::filesystem::path root = std::filesystem::u8path(gd ? gd : "valve") / "models" / "agtr_skins";
	std::error_code ec;

	int written = 0;
	for (const char *w : s_Weapons)
	{
		for (const char *prefix : { "v_", "p_" })
		{
			std::string base = std::string(prefix) + w + ".mdl";
			std::string src = "models/" + base;

			// zaten uretilmisse atla
			bool need = force;
			if (!need)
			{
				for (const SkinTheme &T : s_Themes)
					if (!std::filesystem::exists(root / T.folder / base, ec))
						need = true;
			}
			if (!need)
				continue;

			int len = 0;
			byte *raw = gEngfuncs.COM_LoadFile((char *)src.c_str(), 5, &len);
			if (!raw || len <= 0)
			{
				if (raw)
					gEngfuncs.COM_FreeFile(raw);
				continue;
			}
			std::vector<unsigned char> orig(raw, raw + len);
			gEngfuncs.COM_FreeFile(raw);

			for (const SkinTheme &T : s_Themes)
			{
				std::vector<unsigned char> d = orig;
				if (RecolorModel(d, T) && WriteFileBin(root / T.folder / base, d))
					written++;
			}
		}
	}

	s_Cache.clear();
	s_CachedPack.clear();
	if (written > 0)
		ConPrintf("[AGTR] %d skin dosyasi olusturuldu (models/agtr_skins/AGTR_*)\n", written);
	return written;
}

CON_COMMAND(agtr_skin_generate, "AGTR damgali renk paketlerini yeniden olusturur")
{
	AGTR_Skin_GenerateAgtrPacks(true);
}

std::vector<std::string> AGTR_Skin_ListPacks()
{
	// AGTR paketleri yoksa ilk seferde otomatik olustur
	static bool s_bTriedGenerate = false;
	if (!s_bTriedGenerate)
	{
		s_bTriedGenerate = true;
		AGTR_Skin_GenerateAgtrPacks(false);
	}

	std::vector<std::string> packs;
	std::error_code ec;
	for (auto &r : SearchRoots())
	{
		auto dir = r / "models" / "agtr_skins";
		if (!std::filesystem::is_directory(dir, ec))
			continue;
		for (auto &e : std::filesystem::directory_iterator(dir, ec))
		{
			if (!e.is_directory(ec))
				continue;
			std::string name = e.path().filename().u8string();
			if (IsSafePackName(name.c_str()) && std::find(packs.begin(), packs.end(), name) == packs.end())
				packs.push_back(name);
		}
	}
	std::sort(packs.begin(), packs.end());
	return packs;
}

CON_COMMAND(agtr_skin_list, "Kurulu AGTR skin paketlerini listeler")
{
	auto packs = AGTR_Skin_ListPacks();
	ConPrintf("AGTR skin paketleri (%d):\n", (int)packs.size());
	for (auto &p : packs)
		ConPrintf("  %s\n", p.c_str());
	ConPrintf("Paket klasoru: valve/models/agtr_skins/<paket>/v_*.mdl\n");
}
