#ifndef OPTIONS_AGTR_WEAPON_H
#define OPTIONS_AGTR_WEAPON_H
#include "options_agtr_page.h"

// AGTR "Silah ve Skin" sekmesi
class CAgtrWeaponSubOptions : public CAgtrOptionsPage
{
public:
	DECLARE_CLASS_SIMPLE(CAgtrWeaponSubOptions, CAgtrOptionsPage);

	CAgtrWeaponSubOptions(vgui2::Panel *parent);
	void OnCommand(const char *cmd) override;
	void OnResetData() override;

private:
	void FillPacks();
	CCVarComboBox *m_pPacks = nullptr;
};

#endif
