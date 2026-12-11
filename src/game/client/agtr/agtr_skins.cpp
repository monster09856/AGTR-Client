#include <filesystem>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <cstring>
#include <cstdio>
#include "hud.h"
#include "cl_util.h"
#include "const.h"
#include "cl_entity.h"
#include "com_model.h"
#include "r_studioint.h"
#include "convar.h"
#include "agtr_skins.h"

extern engine_studio_api_t IEngineStudio;

ConVar agtr_skinpack("agtr_skinpack", "", FCVAR_BHL_ARCHIVE, "Silah skin paketi (models/agtr_skins/<paket>/ klasoru, bos = kapali)");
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

	const char *pack = agtr_skinpack.GetString();
	if (!IsSafePackName(pack))
		return orig;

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

std::vector<std::string> AGTR_Skin_ListPacks()
{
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
