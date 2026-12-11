#include <tier1/strtools.h>
#include "hud.h"
#include "cl_util.h"
#include "options_agtr_chat.h"

extern ConVar agtr_hitsound_file;
extern ConVar agtr_killsound_file;
extern ConVar agtr_fx_volume;

namespace
{
// Half-Life ile gelen, her bilgisayarda bulunan sesler
const char *s_HitSounds[] = { "buttons/blip2.wav", "buttons/blip1.wav", "buttons/lightswitch2.wav", "common/wpn_select.wav", "buttons/button9.wav" };
const char *s_KillSounds[] = { "buttons/bell1.wav", "fvox/bell.wav", "buttons/button3.wav", "plats/elevbell1.wav", "buttons/blip1.wav" };

template <size_t N>
void CycleSound(ConVar &cv, const char *(&list)[N])
{
	size_t cur = 0;
	for (size_t i = 0; i < N; i++)
	{
		if (!Q_stricmp(cv.GetString(), list[i]))
		{
			cur = i + 1;
			break;
		}
	}
	const char *next = list[cur % N];
	char buf[128];
	Q_snprintf(buf, sizeof(buf), "%s \"%s\"\n", cv.GetName(), next);
	gEngfuncs.pfnClientCmd(buf);
	PlaySound(next, agtr_fx_volume.GetFloat());
	ConPrintf("[AGTR] %s = %s\n", cv.GetName(), next);
}
}

CAgtrChatSubOptions::CAgtrChatSubOptions(vgui2::Panel *parent)
    : BaseClass(parent, "AgtrChatSubOptions")
{
	AddHeader(0, "#AGTR_Chat_HeaderChat");
	AddCheck(0, "Filter", "#AGTR_Chat_Filter", "agtr_chat_filter", "#AGTR_Chat_Filter_Tip");
	AddCheck(0, "HideServer", "#AGTR_Chat_HideServer", "agtr_chat_hideserver", "#AGTR_Chat_HideServer_Tip");
	AddCheck(0, "OnlyTeam", "#AGTR_Chat_OnlyTeam", "agtr_chat_onlyteam", "#AGTR_Chat_OnlyTeam_Tip");
	AddCheck(0, "MuteAll", "#AGTR_Chat_MuteAll", "cl_mute_all_comms", "#AGTR_Chat_MuteAll_Tip");
	AddCheck(0, "ChatSound", "#AGTR_Chat_Sound", "hud_saytext_sound", "#AGTR_Chat_Sound_Tip");

	AddHeader(1, "#AGTR_Chat_HeaderSound");
	AddCheck(1, "HitSound", "#AGTR_Chat_HitSound", "agtr_hitsound", "#AGTR_Chat_HitSound_Tip");
	AddCheck(1, "KillSound", "#AGTR_Chat_KillSound", "agtr_killsound", "#AGTR_Chat_KillSound_Tip");
	AddCheck(1, "NoSrvSounds", "#AGTR_Fx_NoSrvSounds", "agtr_noserversounds", "#AGTR_Fx_NoSrvSounds_Tip");

	SetInfo("#AGTR_Chat_SoundInfo");
	AddButton("HitTest", "#AGTR_Chat_HitTest", "hittest");
	AddButton("HitNext", "#AGTR_Chat_HitNext", "hitnext");
	AddButton("KillTest", "#AGTR_Chat_KillTest", "killtest");
	AddButton("KillNext", "#AGTR_Chat_KillNext", "killnext");
}

void CAgtrChatSubOptions::OnCommand(const char *cmd)
{
	if (!Q_stricmp(cmd, "hittest"))
		PlaySound(agtr_hitsound_file.GetString(), agtr_fx_volume.GetFloat());
	else if (!Q_stricmp(cmd, "killtest"))
		PlaySound(agtr_killsound_file.GetString(), agtr_fx_volume.GetFloat());
	else if (!Q_stricmp(cmd, "hitnext"))
		CycleSound(agtr_hitsound_file, s_HitSounds);
	else if (!Q_stricmp(cmd, "killnext"))
		CycleSound(agtr_killsound_file, s_KillSounds);
	else
		BaseClass::OnCommand(cmd);
}
