#include <cstdio>
#include <ctime>
#include "hud.h"
#include "cl_util.h"
#include "in_buttons.h"
#include "player_info.h"
#include "agtr_info.h"

ConVar hud_agtr_keys("hud_agtr_keys", "0", FCVAR_BHL_ARCHIVE, "Basilan tuslari ekranda gosterir (W A S D, ziplama, egilme, ates)");
ConVar hud_agtr_keys_y("hud_agtr_keys_y", "0.62", FCVAR_BHL_ARCHIVE, "Tus gostergesinin dikey konumu (0-1 arasi ekran orani)");
ConVar hud_agtr_fps("hud_agtr_fps", "0", FCVAR_BHL_ARCHIVE, "FPS gostergesi");
ConVar hud_agtr_ping("hud_agtr_ping", "0", FCVAR_BHL_ARCHIVE, "Ping gostergesi");
ConVar hud_agtr_clock("hud_agtr_clock", "0", FCVAR_BHL_ARCHIVE, "Gercek saat gostergesi");

DEFINE_HUD_ELEM(CHudAgtrInfo);

void CHudAgtrInfo::Init()
{
	m_iFlags = HUD_ACTIVE | HUD_DRAW_ALWAYS;
}

void CHudAgtrInfo::VidInit()
{
	m_iFrames = 0;
	m_flFpsStart = 0;
}

void CHudAgtrInfo::Draw(float time)
{
	// FPS her karede sayilir (gosterge kapali olsa bile ucuz)
	double now = gEngfuncs.GetAbsoluteTime();
	m_iFrames++;
	if (m_flFpsStart <= 0 || now < m_flFpsStart)
	{
		m_flFpsStart = now;
		m_iFrames = 0;
	}
	else if (now - m_flFpsStart >= 0.5)
	{
		m_iFps = (int)(m_iFrames / (now - m_flFpsStart) + 0.5);
		m_flFpsStart = now;
		m_iFrames = 0;
	}

	if (gHUD.m_iHideHUDDisplay & HIDEHUD_ALL)
		return;

	if (hud_agtr_keys.GetBool() && !gEngfuncs.IsSpectateOnly())
		DrawKeys();

	if (hud_agtr_fps.GetBool() || hud_agtr_ping.GetBool() || hud_agtr_clock.GetBool())
		DrawStats();
}

void CHudAgtrInfo::DrawKey(int x, int y, int w, int h, const char *label, bool down)
{
	int r, g, b;
	gHUD.GetHudColor(HudPart::Common, 0, r, g, b);

	if (down)
		gEngfuncs.pfnFillRGBA(x, y, w, h, r, g, b, 170);
	else
		gEngfuncs.pfnFillRGBA(x, y, w, h, r, g, b, 35); // soluk kutu (eski motorlarda da calisir)

	int tw, th;
	GetConsoleStringSize(label, &tw, &th);
	float col[3];
	if (down)
		col[0] = col[1] = col[2] = 0.05f;
	else
	{
		col[0] = r / 255.0f;
		col[1] = g / 255.0f;
		col[2] = b / 255.0f;
	}
	DrawConsoleString(x + (w - tw) / 2, y + (h - th) / 2, (char *)label, col);
}

void CHudAgtrInfo::DrawKeys()
{
	const int bits = gHUD.m_iKeyBits;
	const int s = 26; // kutu boyu
	const int gap = 3;

	float fy = hud_agtr_keys_y.GetFloat();
	if (fy < 0.05f || fy > 0.95f)
		fy = 0.62f;

	int cx = ScreenWidth / 2;
	int y = (int)(ScreenHeight * fy);

	// 1. satir: W
	DrawKey(cx - s / 2, y, s, s, "W", bits & IN_FORWARD);
	// 2. satir: A S D
	y += s + gap;
	DrawKey(cx - s / 2 - s - gap, y, s, s, "A", bits & IN_MOVELEFT);
	DrawKey(cx - s / 2, y, s, s, "S", bits & IN_BACK);
	DrawKey(cx + s / 2 + gap, y, s, s, "D", bits & IN_MOVERIGHT);
	// 3. satir: ZIPLA, EGIL
	y += s + gap;
	int wide = (3 * s + 2 * gap - gap) / 2;
	DrawKey(cx - s / 2 - s - gap, y, wide, s - 6, "ZIPLA", bits & IN_JUMP);
	DrawKey(cx - s / 2 - s - gap + wide + gap, y, wide, s - 6, "EGIL", bits & IN_DUCK);
	// 4. satir: M1 M2
	y += s - 6 + gap;
	DrawKey(cx - s / 2 - s - gap, y, wide, s - 8, "M1", bits & IN_ATTACK);
	DrawKey(cx - s / 2 - s - gap + wide + gap, y, wide, s - 8, "M2", bits & IN_ATTACK2);
}

void CHudAgtrInfo::DrawStats()
{
	char buf[128];
	buf[0] = 0;
	size_t len = 0;

	if (hud_agtr_fps.GetBool())
		len += snprintf(buf + len, sizeof(buf) - len, "FPS %d   ", m_iFps);

	if (hud_agtr_ping.GetBool() && len < sizeof(buf))
	{
		CPlayerInfo *pi = GetThisPlayerInfo();
		int ping = pi ? pi->GetPing() : 0;
		len += snprintf(buf + len, sizeof(buf) - len, "PING %d   ", ping);
	}

	if (hud_agtr_clock.GetBool() && len < sizeof(buf))
	{
		time_t t = time(nullptr);
		struct tm *lt = localtime(&t);
		if (lt)
			len += snprintf(buf + len, sizeof(buf) - len, "%02d:%02d", lt->tm_hour, lt->tm_min);
	}

	if (!buf[0])
		return;

	int r, g, b;
	gHUD.GetHudColor(HudPart::Common, 0, r, g, b);
	float col[3] = { r / 255.0f, g / 255.0f, b / 255.0f };

	int tw, th;
	GetConsoleStringSize(buf, &tw, &th);
	int x = ScreenWidth - tw - 12;
	int y = 6;
	DrawConsoleString(x, y, buf, col);
}
