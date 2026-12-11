#include <string>
#include <filesystem>
#ifdef _WIN32
// windows.h HSPRITE ile cakistigi icin sadece gereken fonksiyonu bildiriyoruz (shell32)
extern "C" __declspec(dllimport) void *__stdcall ShellExecuteA(void *hwnd, const char *op, const char *file, const char *params, const char *dir, int show);
#endif
#include <tier1/strtools.h>
#include "hud.h"
#include "cl_util.h"
#include "cvar_combo_box.h"
#include "agtr/agtr_skins.h"
#include "options_agtr_weapon.h"

CAgtrWeaponSubOptions::CAgtrWeaponSubOptions(vgui2::Panel *parent)
    : BaseClass(parent, "AgtrWeaponSubOptions")
{
	// Sol sutun: skin paketi
	AddHeader(0, "#AGTR_Wpn_HeaderSkin");
	m_pPacks = AddCombo(0, "SkinPack", "#AGTR_Wpn_Pack", "agtr_skinpack", "#AGTR_Wpn_Pack_Tip");
	FillPacks();
	AddCheck(0, "PModels", "#AGTR_Wpn_PModels", "agtr_skin_pmodels", "#AGTR_Wpn_PModels_Tip");
	AddHeader(0, "#AGTR_Wpn_HeaderGlow");
	AddCheck(0, "Glow", "#AGTR_Wpn_Glow", "agtr_vm_glow", "#AGTR_Wpn_Glow_Tip");
	CCVarComboBox *color = AddCombo(0, "GlowColor", "#AGTR_Wpn_GlowColor", "agtr_vm_glow_color");
	color->AddItem("#AGTR_Wpn_Color_Orange", "255 120 0");
	color->AddItem("#AGTR_Wpn_Color_Red", "255 20 20");
	color->AddItem("#AGTR_Wpn_Color_Blue", "30 120 255");
	color->AddItem("#AGTR_Wpn_Color_Green", "30 255 60");
	color->AddItem("#AGTR_Wpn_Color_Gold", "255 200 30");
	color->AddItem("#AGTR_Wpn_Color_Purple", "170 50 255");
	color->AddItem("#AGTR_Wpn_Color_White", "220 220 220");
	color->AddItem("#AGTR_Wpn_Color_Cyan", "0 230 230");
	CCVarComboBox *size = AddCombo(0, "GlowSize", "#AGTR_Wpn_GlowSize", "agtr_vm_glow_size");
	size->AddItem("#AGTR_Wpn_Size_Thin", "2");
	size->AddItem("#AGTR_Wpn_Size_Normal", "6");
	size->AddItem("#AGTR_Wpn_Size_Thick", "12");

	// Sag sutun: silah gorunumu
	AddHeader(1, "#AGTR_Wpn_HeaderView");
	CCVarComboBox *fov = AddCombo(1, "VmFov", "#AGTR_Wpn_Fov", "cl_viewmodel_fov", "#AGTR_Wpn_Fov_Tip");
	fov->AddItem("#AGTR_Wpn_Fov_Default", "0");
	fov->AddItem("80", "80");
	fov->AddItem("90", "90");
	fov->AddItem("100", "100");
	fov->AddItem("110", "110");
	CCVarComboBox *pos = AddCombo(1, "VmPos", "#AGTR_Wpn_Pos", "cl_viewmodel_ofs_forward", "#AGTR_Wpn_Pos_Tip");
	pos->AddItem("#AGTR_Wpn_Pos_Default", "0");
	pos->AddItem("#AGTR_Wpn_Pos_Back", "-3");
	pos->AddItem("#AGTR_Wpn_Pos_Back2", "-6");
	pos->AddItem("#AGTR_Wpn_Pos_Front", "3");
	AddCheck(1, "AngledBob", "#BHL_AdvOptions_Models_AngledBob", "cl_bob_angled", nullptr);
	AddCheck(1, "NoViewModel", "#BHL_AdvOptions_Models_NoViewmodel", "r_drawviewmodel", nullptr, true);
	AddCheck(1, "NoShells", "#AGTR_Fx_NoShells", "cl_noshells", "#AGTR_Fx_NoShells_Tip");
	AddCheck(1, "NoMuzzle", "#AGTR_Fx_NoMuzzle", "agtr_nomuzzleflash", "#AGTR_Fx_NoMuzzle_Tip");
	AddHeader(1, "#AGTR_Wpn_HeaderStyle");
	AddCheck(1, "FxStyle", "#AGTR_Wpn_FxStyle", "agtr_fx_style", "#AGTR_Wpn_FxStyle_Tip");

	SetInfo("#AGTR_Wpn_Info");
	AddButton("Refresh", "#AGTR_Wpn_Refresh", "refreshpacks");
	AddButton("OpenDir", "#AGTR_Wpn_OpenDir", "opendir");
	AddButton("Regen", "#AGTR_Wpn_Regen", "regenpacks", "#AGTR_Wpn_Regen_Tip");
}

void CAgtrWeaponSubOptions::FillPacks()
{
	m_pPacks->RemoveAll();
	m_pPacks->AddItem("#AGTR_Wpn_Pack_None", "");
	for (const std::string &p : AGTR_Skin_ListPacks())
		m_pPacks->AddItem(p.c_str(), p.c_str());
	m_pPacks->ResetData();
}

void CAgtrWeaponSubOptions::OnResetData()
{
	FillPacks();
	BaseClass::OnResetData();
}

void CAgtrWeaponSubOptions::OnCommand(const char *cmd)
{
	if (!Q_stricmp(cmd, "regenpacks"))
	{
		AGTR_Skin_GenerateAgtrPacks(true);
		FillPacks();
		return;
	}

	if (!Q_stricmp(cmd, "refreshpacks"))
	{
		FillPacks();
		return;
	}

	if (!Q_stricmp(cmd, "opendir"))
	{
#ifdef _WIN32
		const char *gd = gEngfuncs.pfnGetGameDirectory();
		char path[512];
		Q_snprintf(path, sizeof(path), "%s\\models\\agtr_skins", gd ? gd : "valve");
		std::error_code ec;
		std::filesystem::create_directories(std::filesystem::u8path(path), ec);
		ShellExecuteA(nullptr, "open", path, nullptr, nullptr, 1 /* SW_SHOWNORMAL */);
#else
		ConPrintf("[AGTR] Skin klasoru: valve/models/agtr_skins/\n");
#endif
		return;
	}

	BaseClass::OnCommand(cmd);
}
