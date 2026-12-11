#include <cctype>
#include <cstring>
#include "hud.h"
#include "cl_util.h"
#include "convar.h"
#include "player_info.h"
#include "agtr_chat.h"

ConVar agtr_chat_filter("agtr_chat_filter", "0", FCVAR_BHL_ARCHIVE, "Sohbetteki kufurleri yildizla gizler");
ConVar agtr_chat_hideserver("agtr_chat_hideserver", "0", FCVAR_BHL_ARCHIVE, "Sunucu/eklenti mesajlarini sohbette gizler (konsolda kalir)");
ConVar agtr_chat_onlyteam("agtr_chat_onlyteam", "0", FCVAR_BHL_ARCHIVE, "Sadece takim sohbetini gosterir");

ConVar agtr_hitsound("agtr_hitsound", "0", FCVAR_BHL_ARCHIVE, "Rakibe isabet edince ses calar");
ConVar agtr_hitsound_file("agtr_hitsound_file", "buttons/blip2.wav", FCVAR_BHL_ARCHIVE, "Isabet sesi dosyasi (sound/ klasorune gore)");
ConVar agtr_killsound("agtr_killsound", "0", FCVAR_BHL_ARCHIVE, "Birini oldurunce ses calar");
ConVar agtr_killsound_file("agtr_killsound_file", "buttons/bell1.wav", FCVAR_BHL_ARCHIVE, "Oldurme sesi dosyasi (sound/ klasorune gore)");
ConVar agtr_fx_volume("agtr_fx_volume", "0.7", FCVAR_BHL_ARCHIVE, "Isabet/oldurme sesi seviyesi (0-1)");

namespace
{
struct BadWord
{
	const char *word;
	bool whole; // sadece tam kelime olarak eslesir
};

// Turkce + Ingilizce yaygin kufurler (kucuk harf, ASCII ve UTF-8 bicimleri)
const BadWord s_BadWords[] = {
	{ "amk", true }, { "amq", true }, { "aq", true }, { "mk", true }, { "amck", true },
	{ "amina", false }, { "am\xc4\xb1na", false }, { "aminakoy", false }, { "amcik", false }, { "amc\xc4\xb1k", false },
	{ "orospu", false }, { "orosbu", false }, { "oc", true }, { "o\xc3\xa7", true },
	{ "pic", true }, { "pi\xc3\xa7", true },
	{ "siktir", false }, { "sikerim", false }, { "sikeyim", false }, { "sikik", false }, { "sikim", false }, { "sikis", false }, { "siki\xc5\x9f", false },
	{ "yarrak", false }, { "yarak", true }, { "dalyarak", false }, { "dalyarrak", false },
	{ "got", true }, { "g\xc3\xb6t", true }, { "gotveren", false }, { "g\xc3\xb6tveren", false },
	{ "anani", false }, { "anan\xc4\xb1", false }, { "ananin", false }, { "anan\xc4\xb1n", false },
	{ "pezevenk", false }, { "kahpe", false }, { "ibne", false }, { "gavat", false }, { "kaltak", false }, { "yavsak", false }, { "yav\xc5\x9f" "ak", false },
	{ "fuck", false }, { "shit", false }, { "bitch", false }, { "cunt", false }, { "whore", false }, { "nigger", false }, { "faggot", false },
};

inline bool IsWordChar(unsigned char c)
{
	return isalnum(c) || c >= 0x80;
}

void CensorWord(char *msg, const BadWord &bw)
{
	size_t wl = strlen(bw.word);
	for (char *p = msg; *p; p++)
	{
		size_t i = 0;
		while (i < wl && p[i] && tolower((unsigned char)p[i]) == (unsigned char)bw.word[i])
			i++;
		if (i != wl)
			continue;

		if (bw.whole)
		{
			bool startOk = (p == msg) || !IsWordChar((unsigned char)p[-1]);
			bool endOk = !IsWordChar((unsigned char)p[wl]);
			if (!startOk || !endOk)
				continue;
		}

		// UTF-8 karakter sayisi kadar yildiz koy, kalan byte'lari kaydir
		size_t chars = 0;
		for (size_t k = 0; k < wl; k++)
			if (((unsigned char)p[k] & 0xC0) != 0x80)
				chars++;
		memset(p, '*', chars);
		if (chars < wl)
			memmove(p + chars, p + wl, strlen(p + wl) + 1);
		p += chars - 1;
	}
}

// Oyuncu mesajlarinda "\x02Isim: mesaj" -> sadece mesaj kismini filtrele
char *FindTextPart(char *msg)
{
	if ((unsigned char)msg[0] == 2)
	{
		char *colon = strstr(msg, ": ");
		if (colon)
			return colon + 2;
	}
	return msg;
}

float s_flLastHit = 0;
}

bool AGTR_Chat_Filter(int playerIndex, char *msg, size_t size)
{
	(void)size;

	if (playerIndex == 0 && agtr_chat_hideserver.GetBool())
		return false;

	if (agtr_chat_onlyteam.GetBool() && playerIndex > 0)
	{
		// Takim mesajlarinda AG/HL "(TEAM)" ya da "(TAKIM)" etiketi bulunur
		CPlayerInfo *me = GetThisPlayerInfo();
		bool own = me && me->GetIndex() == playerIndex;
		if (!own && !strstr(msg, "(TEAM)") && !strstr(msg, "(TAKIM)"))
			return false;
	}

	if (agtr_chat_filter.GetBool() && playerIndex > 0)
	{
		char *text = FindTextPart(msg);
		for (const BadWord &bw : s_BadWords)
			CensorWord(text, bw);
	}

	return true;
}

void AGTR_Snd_OnLocalHit()
{
	if (!agtr_hitsound.GetBool())
		return;

	// Pompali tek atista 6 saçma atar, tek ses cal
	float now = gEngfuncs.GetClientTime();
	if (now - s_flLastHit < 0.06f && now >= s_flLastHit)
		return;
	s_flLastHit = now;

	PlaySound(agtr_hitsound_file.GetString(), agtr_fx_volume.GetFloat());
}

void AGTR_Snd_OnDeath(int killer, int victim)
{
	if (!agtr_killsound.GetBool())
		return;

	CPlayerInfo *me = GetThisPlayerInfo();
	if (!me || killer != me->GetIndex() || victim == killer)
		return;

	PlaySound(agtr_killsound_file.GetString(), agtr_fx_volume.GetFloat());
}
