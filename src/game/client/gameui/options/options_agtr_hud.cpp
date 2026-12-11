#include <tier1/strtools.h>
#include "hud.h"
#include "cl_util.h"
#include "options_agtr_hud.h"

CAgtrHudSubOptions::CAgtrHudSubOptions(vgui2::Panel *parent)
    : BaseClass(parent, "AgtrHudSubOptions")
{
	// Sol sutun: ekran gostergeleri
	AddHeader(0, "#AGTR_Hud_HeaderInfo");
	AddCheck(0, "Keys", "#AGTR_Hud_Keys", "hud_agtr_keys", "#AGTR_Hud_Keys_Tip");
	AddCheck(0, "Fps", "#AGTR_Hud_Fps", "hud_agtr_fps", "#AGTR_Hud_Fps_Tip");
	AddCheck(0, "Ping", "#AGTR_Hud_Ping", "hud_agtr_ping", "#AGTR_Hud_Ping_Tip");
	AddCheck(0, "Clock", "#AGTR_Hud_Clock", "hud_agtr_clock", "#AGTR_Hud_Clock_Tip");
	AddCheck(0, "Speed", "#AGTR_Hud_Speed", "hud_speedometer", "#AGTR_Hud_Speed_Tip");
	AddCheck(0, "JumpSpeed", "#AGTR_Hud_JumpSpeed", "hud_jumpspeed", "#AGTR_Hud_JumpSpeed_Tip");

	// Sag sutun: oynanis ve performans
	AddHeader(1, "#AGTR_Hud_HeaderGame");
	AddCheck(1, "FastSwitch", "#AGTR_Hud_FastSwitch", "hud_fastswitch", "#AGTR_Hud_FastSwitch_Tip");
	AddCheck(1, "AutoDemo", "#AGTR_Hud_AutoDemo", "results_demo_autorecord", "#AGTR_Hud_AutoDemo_Tip");
	AddHeader(1, "#AGTR_Hud_HeaderPerf");
	AddCheck(1, "VSync", "#AGTR_Hud_VSync", "gl_vsync", "#AGTR_Hud_VSync_Tip");
	AddCheck(1, "Detail", "#AGTR_Hud_Detail", "r_detailtextures", "#AGTR_Hud_Detail_Tip");
	AddCheck(1, "HiModels", "#AGTR_Hud_HiModels", "cl_himodels", "#AGTR_Hud_HiModels_Tip");

	SetInfo("#AGTR_Hud_FpsInfo");
	AddButton("Fps100", "#AGTR_Hud_Fps100", "fps 100");
	AddButton("Fps144", "#AGTR_Hud_Fps144", "fps 144");
	AddButton("Fps200", "#AGTR_Hud_Fps200", "fps 200");
	AddButton("Fps250", "#AGTR_Hud_Fps250", "fps 250");
}

void CAgtrHudSubOptions::OnCommand(const char *cmd)
{
	// "fps N": fps_max hemen uygulanir
	if (!Q_strnicmp(cmd, "fps ", 4))
	{
		int fps = atoi(cmd + 4);
		if (fps >= 30 && fps <= 1000)
		{
			char buf[64];
			Q_snprintf(buf, sizeof(buf), "fps_max %d\n", fps);
			gEngfuncs.pfnClientCmd(buf);
			ConPrintf("[AGTR] fps_max %d\n", fps);
		}
		return;
	}

	BaseClass::OnCommand(cmd);
}
