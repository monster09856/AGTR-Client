#ifndef OPTIONS_AGTR_HUD_H
#define OPTIONS_AGTR_HUD_H
#include "options_agtr_page.h"

// AGTR "HUD ve Performans" sekmesi
class CAgtrHudSubOptions : public CAgtrOptionsPage
{
public:
	DECLARE_CLASS_SIMPLE(CAgtrHudSubOptions, CAgtrOptionsPage);

	CAgtrHudSubOptions(vgui2::Panel *parent);
	void OnCommand(const char *cmd) override;
};

#endif
