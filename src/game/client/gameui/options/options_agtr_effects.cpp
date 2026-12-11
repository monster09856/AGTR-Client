#include <tier1/strtools.h>
#include "options_agtr_effects.h"

CAgtrEffectsSubOptions::CAgtrEffectsSubOptions(vgui2::Panel *parent)
    : BaseClass(parent, "AgtrEffectsSubOptions")
{
	// Sol sutun: kan, cesetler, ekran
	AddHeader(0, "#AGTR_Fx_HeaderBlood");
	AddCheck(0, "NoBlood", "#AGTR_Fx_NoBlood", "agtr_noblood", "#AGTR_Fx_NoBlood_Tip");
	AddCheck(0, "NoGibs", "#AGTR_Fx_NoGibs", "agtr_nogibs", "#AGTR_Fx_NoGibs_Tip");
	AddCheck(0, "HideCorpses", "#AGTR_Fx_HideCorpses", "cl_hidecorpses", "#AGTR_Fx_HideCorpses_Tip");
	AddCheck(0, "NoDecals", "#AGTR_Fx_NoDecals", "agtr_nodecals", "#AGTR_Fx_NoDecals_Tip");
	AddHeader(0, "#AGTR_Fx_HeaderScreen");
	AddCheck(0, "NoShake", "#AGTR_Fx_NoShake", "agtr_noshake", "#AGTR_Fx_NoShake_Tip");
	AddCheck(0, "NoFade", "#AGTR_Fx_NoFade", "agtr_noscreenfade", "#AGTR_Fx_NoFade_Tip");
	AddCheck(0, "NoPain", "#AGTR_Fx_NoPain", "agtr_nopain", "#AGTR_Fx_NoPain_Tip");

	// Sag sutun: patlama, silah, isik, ses
	AddHeader(1, "#AGTR_Fx_HeaderExplosion");
	AddCheck(1, "NoSmoke", "#AGTR_Fx_NoSmoke", "agtr_nosmoke", "#AGTR_Fx_NoSmoke_Tip");
	AddCheck(1, "NoExplosion", "#AGTR_Fx_NoExplosion", "agtr_noexplosion", "#AGTR_Fx_NoExplosion_Tip");
	AddCheck(1, "NoSparks", "#AGTR_Fx_NoSparks", "agtr_nosparks", "#AGTR_Fx_NoSparks_Tip");
	AddHeader(1, "#AGTR_Fx_HeaderWeapon");
	AddCheck(1, "NoMuzzle", "#AGTR_Fx_NoMuzzle", "agtr_nomuzzleflash", "#AGTR_Fx_NoMuzzle_Tip");
	AddCheck(1, "NoShells", "#AGTR_Fx_NoShells", "cl_noshells", "#AGTR_Fx_NoShells_Tip");
	AddCheck(1, "NoDynLight", "#AGTR_Fx_NoDynLight", "r_dynamic_ent_light", "#AGTR_Fx_NoDynLight_Tip", true);
	AddHeader(1, "#AGTR_Fx_HeaderSound");
	AddCheck(1, "NoSrvSounds", "#AGTR_Fx_NoSrvSounds", "agtr_noserversounds", "#AGTR_Fx_NoSrvSounds_Tip");

	SetInfo("#AGTR_Fx_Info");
	AddButton("AllOff", "#AGTR_Fx_AllOff", "AllOff");
	AddButton("AllOn", "#AGTR_Fx_AllOn", "AllOn");
}

void CAgtrEffectsSubOptions::OnCommand(const char *cmd)
{
	// Bu sekmedeki her kutu "efekti kapat" anlamina geliyor
	if (!Q_stricmp(cmd, "AllOff"))
		SetAllChecks(true); // dusuk sistem modu
	else if (!Q_stricmp(cmd, "AllOn"))
		SetAllChecks(false); // varsayilan
	else
		BaseClass::OnCommand(cmd);
}
