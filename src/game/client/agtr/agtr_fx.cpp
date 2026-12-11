// AGTR Client - Efekt filtreleri (bkz. agtr_fx.h)
#include <cstring>
#include "hud.h"
#include "cl_util.h"
#include "const.h"
#include "cl_entity.h"
#include "com_model.h"
#include <tier1/strtools.h>
#include "r_efx.h"
#include "parsemsg.h"
#include "convar.h"
#include "screenfade.h"
#include "agtr_fx.h"

// ---- Ayarlar (oyuncu menuden degistirir, config'e kaydedilir) ----
ConVar agtr_noblood("agtr_noblood", "0", FCVAR_BHL_ARCHIVE, "Kan efektlerini (sicrama, puskurme) kapatir");
ConVar agtr_nogibs("agtr_nogibs", "0", FCVAR_BHL_ARCHIVE, "Parcalanma (gib) modellerini gizler");
ConVar agtr_nosmoke("agtr_nosmoke", "0", FCVAR_BHL_ARCHIVE, "Patlama ve silah dumanlarini kapatir");
ConVar agtr_noexplosion("agtr_noexplosion", "0", FCVAR_BHL_ARCHIVE, "Patlama ates toplarini kapatir");
ConVar agtr_nomuzzleflash("agtr_nomuzzleflash", "0", FCVAR_BHL_ARCHIVE, "Namlu atesini kapatir");
ConVar agtr_nodecals("agtr_nodecals", "0", FCVAR_BHL_ARCHIVE, "Duvardaki kursun deliklerini ve kan izlerini kapatir");
ConVar agtr_noshake("agtr_noshake", "0", FCVAR_BHL_ARCHIVE, "Ekran sarsintisini kapatir (patlama, deprem vb.)");
ConVar agtr_noscreenfade("agtr_noscreenfade", "0", FCVAR_BHL_ARCHIVE, "Sunucunun ekrani renklendirme/karartma efektlerini kapatir");
ConVar agtr_nopain("agtr_nopain", "0", FCVAR_BHL_ARCHIVE, "Hasar yonu gostergelerini (kirmizi oklar) kapatir");
ConVar agtr_noserversounds("agtr_noserversounds", "0", FCVAR_BHL_ARCHIVE, "Sunucunun calidigi duyuru/muzik seslerini (spk, play, mp3) engeller");
ConVar agtr_fx_style("agtr_fx_style", "1", FCVAR_BHL_ARCHIVE, "1 = AGTR namlu atesi ve patlama gorunumu, 0 = orijinal");
ConVar agtr_nosparks("agtr_nosparks", "0", FCVAR_BHL_ARCHIVE, "Kivilcim ve sekme efektlerini kapatir");

static int s_iServerDeny = 0; // sunucunun yasakladigi bitler

// Model adlari (kucuk harf, "sprites/" veya "models/" ile birlikte)
static const char *s_BloodModels[] = {
	"sprites/blood.spr",
	"sprites/bloodspray.spr",
	"sprites/blooddrop.spr",
};

static const char *s_SmokeModels[] = {
	"sprites/steam1.spr",
	"sprites/smoke.spr",
	"sprites/smokepuff.spr",
	"sprites/black_smoke1.spr",
	"sprites/black_smoke2.spr",
	"sprites/black_smoke3.spr",
	"sprites/black_smoke4.spr",
	"sprites/wsmoke1.spr",
};

static const char *s_ExplosionModels[] = {
	"sprites/zerogxplode.spr",
	"sprites/explode1.spr",
	"sprites/eexplo.spr",
	"sprites/fexplo.spr",
	"sprites/fexplo1.spr",
	"sprites/wxplo1.spr",
	"sprites/xflare1.spr",
	"sprites/agtr/zerogxplode.spr",
};

static const char *s_SparkModels[] = {
	"sprites/richo1.spr",
	"sprites/richo2.spr",
	"sprites/muzzleflash1.spr",
	"sprites/agtr/muzzleflash1.spr",
};

// AGTR efekt sprite'lari: orijinal ad -> sprites/agtr/ karsiligi
static const char *s_StyleSprites[][2] = {
	{ "sprites/muzzleflash1.spr", "sprites/agtr/muzzleflash1.spr" },
	{ "sprites/muzzleflash2.spr", "sprites/agtr/muzzleflash2.spr" },
	{ "sprites/muzzleflash3.spr", "sprites/agtr/muzzleflash3.spr" },
	{ "sprites/zerogxplode.spr", "sprites/agtr/zerogxplode.spr" },
};
static constexpr int STYLE_COUNT = sizeof(s_StyleSprites) / sizeof(s_StyleSprites[0]);
static model_t *s_pStyleModels[STYLE_COUNT] = {};
static bool s_bStyleLoaded = false;

static void LoadStyleSprites()
{
	s_bStyleLoaded = true;
	for (int i = 0; i < STYLE_COUNT; i++)
	{
		int idx = 0;
		model_t *m = gEngfuncs.CL_LoadModel(s_StyleSprites[i][1], &idx);
		s_pStyleModels[i] = (m && m->type == mod_sprite) ? m : nullptr;
	}
}

template <size_t N>
static bool NameInList(const char *name, const char *(&list)[N])
{
	for (size_t i = 0; i < N; i++)
	{
		if (!Q_stricmp(name, list[i]))
			return true;
	}
	return false;
}

static inline bool Enabled(ConVar &cv, int bit)
{
	return cv.GetBool() && !(s_iServerDeny & bit);
}

// ---- Sunucu kontrol mesaji ----
// AGTRCtl: long denyMask
static int MsgFunc_AGTRCtl(const char *pszName, int iSize, void *pbuf)
{
	BEGIN_READ(pbuf, iSize);
	s_iServerDeny = READ_LONG();
	return 1;
}

int AGTR_FX_GetServerDenyMask()
{
	return s_iServerDeny;
}

void AGTR_FX_Init()
{
	gEngfuncs.pfnHookUserMsg((char *)"AGTRCtl", MsgFunc_AGTRCtl);
}

void AGTR_FX_VidInit()
{
	// Her harita/sunucu degisiminde serbest moda don; sunucu isterse tekrar gonderir
	s_iServerDeny = 0;

	// Harita degisince model listesi yenilenir, sprite'lari tekrar yukle
	s_bStyleLoaded = false;
	for (model_t *&m : s_pStyleModels)
		m = nullptr;
}

// r_decals motor ayarini oyuncunun secimine gore yonet
void AGTR_FX_Frame()
{
	static int s_iLastState = -1;
	static float s_flSavedDecals = 4096.0f;

	int state = Enabled(agtr_nodecals, AGTR_FX_DECALS) ? 1 : 0;
	if (state == s_iLastState)
		return;

	cvar_t *r_decals = gEngfuncs.pfnGetCvarPointer("r_decals");
	if (!r_decals)
		return;

	if (state)
	{
		if (r_decals->value > 0)
			s_flSavedDecals = r_decals->value;
		gEngfuncs.Cvar_SetValue("r_decals", 0);
	}
	else if (s_iLastState == 1)
	{
		gEngfuncs.Cvar_SetValue("r_decals", s_flSavedDecals);
	}

	s_iLastState = state;
}

void AGTR_FX_FilterTempEnts(TEMPENTITY *pActive, double clientTime)
{
	bool blood = Enabled(agtr_noblood, AGTR_FX_BLOOD);
	bool smoke = Enabled(agtr_nosmoke, AGTR_FX_SMOKE);
	bool expl = Enabled(agtr_noexplosion, AGTR_FX_EXPLOSION);
	bool sparks = Enabled(agtr_nosparks, AGTR_FX_SPARKS);
	bool gibs = Enabled(agtr_nogibs, AGTR_FX_GIBS);

	bool style = agtr_fx_style.GetBool();

	if (!blood && !smoke && !expl && !sparks && !gibs && !style)
		return;

	if (style && !s_bStyleLoaded)
		LoadStyleSprites();

	for (TEMPENTITY *p = pActive; p; p = p->next)
	{
		model_t *mdl = p->entity.model;
		if (!mdl || !mdl->name[0])
			continue;

		const char *name = mdl->name;
		bool kill = (blood && NameInList(name, s_BloodModels))
		    || (smoke && NameInList(name, s_SmokeModels))
		    || (expl && NameInList(name, s_ExplosionModels))
		    || (sparks && NameInList(name, s_SparkModels))
		    || (gibs && (strstr(name, "gibs") || strstr(name, "GIBS")));

		if (kill)
		{
			// Bir sonraki simulasyon adiminda temizlenir
			p->die = (float)clientTime - 1.0f;
			p->flags &= ~FTENT_FADEOUT;
			p->entity.curstate.renderamt = 0;
		}
		else if (style)
		{
			for (int i = 0; i < STYLE_COUNT; i++)
			{
				if (s_pStyleModels[i] && !Q_stricmp(name, s_StyleSprites[i][0]))
				{
					p->entity.model = s_pStyleModels[i];
					break;
				}
			}
		}
	}
}

bool AGTR_FX_ShouldHideEntity(cl_entity_s *ent, const char *modelname)
{
	if (!modelname || !modelname[0])
		return false;

	if (Enabled(agtr_nogibs, AGTR_FX_GIBS) && (strstr(modelname, "gibs") || strstr(modelname, "GIBS")))
		return true;

	return false;
}

bool AGTR_FX_NoMuzzleFlash()
{
	return Enabled(agtr_nomuzzleflash, AGTR_FX_MUZZLEFLASH);
}

bool AGTR_FX_NoShake()
{
	return Enabled(agtr_noshake, AGTR_FX_SHAKE);
}

bool AGTR_FX_NoScreenFade()
{
	return Enabled(agtr_noscreenfade, AGTR_FX_SCREENFADE);
}

bool AGTR_FX_NoPain()
{
	return Enabled(agtr_nopain, AGTR_FX_PAIN);
}

bool AGTR_FX_NoExplosionParticles()
{
	return Enabled(agtr_nosparks, AGTR_FX_SPARKS);
}

bool AGTR_FX_IsBlockedServerSoundCmd(const char *cmdName)
{
	if (!Enabled(agtr_noserversounds, AGTR_FX_SERVERSOUNDS) || !cmdName)
		return false;

	static const char *s_SoundCmds[] = { "spk", "play", "playvol", "speak", "mp3", "cd" };
	for (const char *c : s_SoundCmds)
	{
		if (!Q_stricmp(cmdName, c))
			return true;
	}
	return false;
}

void AGTR_FX_ClearScreenFade()
{
	if (!AGTR_FX_NoScreenFade())
		return;

	screenfade_t sf;
	gEngfuncs.pfnGetScreenFade(reinterpret_cast<screenfade_s **>(&sf)); // SDK imzasi hatali, motor struct pointer bekler
	if (sf.fadealpha == 0 && sf.fadeEnd == 0 && sf.fadeReset == 0)
		return;

	sf.fadealpha = 0;
	sf.fadeEnd = 0;
	sf.fadeReset = 0;
	sf.fadeFlags = 0;
	gEngfuncs.pfnSetScreenFade(reinterpret_cast<screenfade_s **>(&sf));
}
