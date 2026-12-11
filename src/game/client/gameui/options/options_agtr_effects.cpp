#include <vgui_controls/Label.h>
#include <vgui_controls/Button.h>
#include <vgui_controls/Tooltip.h>
#include <KeyValues.h>
#include "client_vgui.h"
#include "cvar_check_button.h"
#include "options_agtr_effects.h"
#include "hud.h"
#include "cl_util.h"

CAgtrEffectsSubOptions::CAgtrEffectsSubOptions(vgui2::Panel *parent)
    : BaseClass(parent, "AgtrEffectsSubOptions")
{
	SetSize(100, 100); // Silence "parent not sized yet" warning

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

	m_pInfo = new vgui2::Label(this, "Info", "#AGTR_Fx_Info");
	m_pAllOff = new vgui2::Button(this, "AllOff", "#AGTR_Fx_AllOff", this, "AllOff");
	m_pAllOn = new vgui2::Button(this, "AllOn", "#AGTR_Fx_AllOn", this, "AllOn");
}

void CAgtrEffectsSubOptions::AddHeader(int column, const char *text)
{
	Row r;
	r.header = new vgui2::Label(this, "", text);
	r.column = column;
	m_Rows.push_back(r);
}

void CAgtrEffectsSubOptions::AddCheck(int column, const char *name, const char *text, const char *cvar, const char *tooltip, bool inverse)
{
	Row r;
	r.check = new CCvarCheckButton(this, name, text, cvar, inverse);
	r.check->GetTooltip()->SetText(tooltip);
	r.column = column;
	m_Rows.push_back(r);
}

void CAgtrEffectsSubOptions::PerformLayout()
{
	BaseClass::PerformLayout();

	int wide, tall;
	GetSize(wide, tall);

	const int margin = 14;
	const int colWide = (wide - margin * 3) / 2;
	const int rowTall = 20;
	int y[2] = { 10, 10 };

	for (Row &r : m_Rows)
	{
		int x = margin + r.column * (colWide + margin);
		if (r.header)
		{
			if (y[r.column] > 10)
				y[r.column] += 4;
			r.header->SetBounds(x, y[r.column], colWide, rowTall);
			y[r.column] += rowTall;
		}
		else
		{
			r.check->SetBounds(x + 8, y[r.column], colWide - 8, rowTall);
			y[r.column] += rowTall;
		}
	}

	const int btnTall = 24;
	const int btnWide = (wide - margin * 3) / 2;
	int btnY = tall - btnTall - 10;
	m_pAllOff->SetBounds(margin, btnY, btnWide, btnTall);
	m_pAllOn->SetBounds(margin * 2 + btnWide, btnY, btnWide, btnTall);
	m_pInfo->SetBounds(margin, btnY - 26, wide - margin * 2, 22);
}

void CAgtrEffectsSubOptions::OnCommand(const char *cmd)
{
	// "AllOff": butun efektleri kapat (dusuk sistem modu)
	// "AllOn": butun efektleri ac (varsayilan)
	bool allOff = !Q_stricmp(cmd, "AllOff");
	bool allOn = !Q_stricmp(cmd, "AllOn");

	if (!allOff && !allOn)
	{
		BaseClass::OnCommand(cmd);
		return;
	}

	for (Row &r : m_Rows)
	{
		if (!r.check)
			continue;
		// Bu sekmedeki her kutu "efekti kapat" anlamina geliyor
		r.check->SetSelected(allOff);
	}

	PostActionSignal(new KeyValues("ApplyButtonEnable"));
}

void CAgtrEffectsSubOptions::OnResetData()
{
	for (Row &r : m_Rows)
	{
		if (r.check)
			r.check->ResetData();
	}
}

void CAgtrEffectsSubOptions::OnApplyChanges()
{
	for (Row &r : m_Rows)
	{
		if (r.check)
			r.check->ApplyChanges();
	}
}
