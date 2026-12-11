// AGTR Client - Efekt filtreleri
// Kan, parcalanma, patlama dumani/atesi, namlu atesi, duvar izleri vb.
// efektleri istemci tarafinda kapatir.
//
// Sunucu kontrolu: sunucu "AGTRCtl" mesajiyla belirli ayarlari yasaklayabilir.
// Varsayilan: hicbir sey yasak degil (her sey serbest).
#ifndef AGTR_FX_H
#define AGTR_FX_H

struct tempent_s;
struct cl_entity_s;

// Sunucunun yasaklayabilecegi ayar bitleri
enum EAgtrFxBit
{
	AGTR_FX_BLOOD = (1 << 0),
	AGTR_FX_GIBS = (1 << 1),
	AGTR_FX_SMOKE = (1 << 2),
	AGTR_FX_EXPLOSION = (1 << 3),
	AGTR_FX_MUZZLEFLASH = (1 << 4),
	AGTR_FX_DECALS = (1 << 5),
	AGTR_FX_SPARKS = (1 << 6),
	AGTR_FX_DLIGHTS = (1 << 7),
};

void AGTR_FX_Init();
void AGTR_FX_VidInit();
void AGTR_FX_Frame();

// Aktif gecici entity listesinde kapatilan efektleri oldurur
void AGTR_FX_FilterTempEnts(tempent_s *pActive, double clientTime);

// HUD_AddEntity'den cagrilir: 0 donerse entity cizilmez
bool AGTR_FX_ShouldHideEntity(cl_entity_s *ent, const char *modelname);

bool AGTR_FX_NoMuzzleFlash();

// Sunucunun yasakladigi bitler (0 = hepsi serbest)
int AGTR_FX_GetServerDenyMask();

#endif
