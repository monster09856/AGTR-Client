#include <string>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <cstring>
#include <appversion.h>
#include "hud.h"
#include "cl_util.h"
#include "convar.h"
#include "agtr_sha256.h"
#include "agtr_ac_scan.h"
#include "agtr_ac_key.h" // derleme sirasinda uretilir (CMake), gizli anahtar
#include "agtr_ac.h"

namespace
{
float s_flLastChallenge = -1000;

std::string GetKey()
{
	// Anahtar ikili dosyada acik metin durmasin diye XOR'lu tutulur
	std::string k;
	for (size_t i = 0; i < sizeof(AGTR_AC_KEY_BYTES); i++)
		k += (char)(AGTR_AC_KEY_BYTES[i] ^ (0x5A + (i * 7 & 0x3F)));
	return k;
}

int CheckCvars()
{
	// sv_cheats 0 sunucuda motor bunlari zaten engeller; burada sadece tespit
	struct
	{
		const char *name;
		float normal;
	} checks[] = {
		{ "gl_wireframe", 0 }, { "r_fullbright", 0 }, { "r_drawentities", 1 }, { "gl_zmax", 4096 },
		{ "r_lightmap", 0 }, { "gl_alphamin", 0.25f },
	};
	for (auto &c : checks)
	{
		cvar_t *cv = gEngfuncs.pfnGetCvarPointer(c.name);
		if (!cv)
			continue;
		bool bad = !strcmp(c.name, "r_drawentities") ? (cv->value > 1.0f || cv->value < 1.0f)
		                                              : (!strcmp(c.name, "gl_zmax") ? cv->value < 2048.0f
		                                                                               : (!strcmp(c.name, "gl_alphamin") ? cv->value < 0.1f : cv->value != c.normal));
		if (bad)
			return AGTR_AC_CVAR;
	}
	return 0;
}

bool IsSafeToken(const char *s)
{
	if (!s || !*s || strlen(s) > 24)
		return false;
	for (; *s; s++)
		if (!isalnum((unsigned char)*s))
			return false;
	return true;
}

void ChallengeCmd()
{
	if (gEngfuncs.Cmd_Argc() < 2)
		return;
	// Argv'yi hemen kopyala: pfnServerCmd komut tamponunu yeniden ayristirip bu isaretciyi bozar
	const std::string nonceStr = gEngfuncs.Cmd_Argv(1);
	if (!IsSafeToken(nonceStr.c_str()))
		return;
	const char *nonce = nonceStr.c_str();

	// Sunucu spam yapmasin: en fazla 5 saniyede bir
	float now = gEngfuncs.GetClientTime();
	if (now - s_flLastChallenge < 5.0f && now >= s_flLastChallenge)
		return;
	s_flLastChallenge = now;

	std::vector<AgtrAcModule> mods;
	int flags = AGTR_AC_ScanPlatform(mods);
	flags |= CheckCvars();

	char flagStr[16];
	snprintf(flagStr, sizeof(flagStr), "%d", flags);
	std::string sig = agtr::Sha256Hex(GetKey() + ":" + nonceStr + ":" + flagStr).substr(0, 16);

	char cmd[256];
	snprintf(cmd, sizeof(cmd), "agtr_ac_resp %s %s %s %s\n", nonce, flagStr, APP_VERSION, sig.c_str());
	gEngfuncs.pfnServerCmd(cmd);

	// supheli modulleri bildir (sunucu sadece loglar)
	for (const AgtrAcModule &m : mods)
	{
		std::string name;
		for (char c : m.name)
			name += (isalnum((unsigned char)c) || c == '.' || c == '_' || c == '-') ? c : '_';
		if (name.size() > 40)
			name.resize(40);
		snprintf(cmd, sizeof(cmd), "agtr_ac_mod %s %c %s\n", nonce, m.cls, name.c_str());
		gEngfuncs.pfnServerCmd(cmd);
	}
}
}

void AGTR_AC_Init()
{
	gEngfuncs.pfnAddCommand("agtr_ac_challenge", ChallengeCmd);
}
