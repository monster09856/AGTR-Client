#ifndef OPTIONS_AGTR_EFFECTS_H
#define OPTIONS_AGTR_EFFECTS_H
#include "options_agtr_page.h"

// AGTR "Efektler" sekmesi: kan, duman, patlama, namlu atesi vb. ac/kapa
class CAgtrEffectsSubOptions : public CAgtrOptionsPage
{
public:
	DECLARE_CLASS_SIMPLE(CAgtrEffectsSubOptions, CAgtrOptionsPage);

	CAgtrEffectsSubOptions(vgui2::Panel *parent);
	void OnCommand(const char *cmd) override;
};

#endif
