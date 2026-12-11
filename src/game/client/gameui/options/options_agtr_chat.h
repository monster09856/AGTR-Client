#ifndef OPTIONS_AGTR_CHAT_H
#define OPTIONS_AGTR_CHAT_H
#include "options_agtr_page.h"

// AGTR "Sohbet ve Ses" sekmesi
class CAgtrChatSubOptions : public CAgtrOptionsPage
{
public:
	DECLARE_CLASS_SIMPLE(CAgtrChatSubOptions, CAgtrOptionsPage);

	CAgtrChatSubOptions(vgui2::Panel *parent);
	void OnCommand(const char *cmd) override;
};

#endif
