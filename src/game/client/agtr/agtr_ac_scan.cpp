// NOT: Bu dosya precompiled header kullanmaz (windows.h, HSPRITE ile cakisiyor)
#include "agtr_ac_scan.h"
#include <algorithm>
#include <cctype>
#include <cstring>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#undef UNICODE
#undef _UNICODE
#include <windows.h>
#include <tlhelp32.h>

namespace
{
std::string Lower(std::string s)
{
	std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)tolower(c); });
	return s;
}

std::string DirOf(const std::string &p)
{
	size_t i = p.find_last_of("\\/");
	return i == std::string::npos ? std::string() : p.substr(0, i);
}

std::string BaseOf(const std::string &p)
{
	size_t i = p.find_last_of("\\/");
	return i == std::string::npos ? p : p.substr(i + 1);
}

bool StartsWith(const std::string &s, const std::string &pre)
{
	return !pre.empty() && s.compare(0, pre.size(), pre) == 0;
}

const char *s_ProxyNames[] = {
	"d3d9.dll", "d3d8.dll", "ddraw.dll", "dinput.dll", "dinput8.dll", "winmm.dll", "version.dll",
	"dsound.dll", "wsock32.dll", "ws2_32.dll", "winhttp.dll", "xinput1_3.dll", "dxgi.dll", "glu32.dll", "hid.dll"
};

// Oyun klasorunde normalde bulunan dosyalar
const char *s_GameKnown[] = {
	"hl.exe", "hw.dll", "sw.dll", "steam_api.dll", "sdl2.dll", "filesystem_stdio.dll", "tier0.dll", "vstdlib.dll",
	"client.dll", "gameui.dll", "vgui.dll", "vgui2.dll", "mss32.dll", "a3dapi.dll", "voice_speex.dll", "voice_miles.dll",
	"steamclient.dll", "chromehtml.dll", "libcef.dll", "hl.dll", "mp.dll", "icudt.dll", "fmod.dll", "steam.dll",
	"crashhandler.dll", "dbg.dll", "game_controller.dll", "demoplayer.dll", "steamfossilizevulkanlayer.dll", "xinput1_4.dll",
};

// Bilinen zararsiz katmanlar (overlay, kayit, ekran karti)
const char *s_SafeAnywhere[] = {
	"gameoverlayrenderer", "discord", "graphics-hook", "obs-", "nvspcap", "nvcamera", "rtsshooks", "rtss",
	"overwolf", "medal", "bdcam", "fraps", "action_x86", "amdhook", "atidxx", "nvd3d", "nvogl", "nvoglv", "atioglxx",
	"igdumd", "ig9icd", "ig7icd", "ig75icd", "mumble", "teamspeak", "ts3", "steamclient", "steam_api",
};

bool InList(const std::string &name, const char *const *list, size_t n)
{
	for (size_t i = 0; i < n; i++)
		if (name == list[i])
			return true;
	return false;
}

bool ContainsAny(const std::string &name, const char *const *list, size_t n)
{
	for (size_t i = 0; i < n; i++)
		if (name.find(list[i]) != std::string::npos)
			return true;
	return false;
}
}

int AGTR_AC_ScanPlatform(std::vector<AgtrAcModule> &out)
{
	int flags = 0;
	out.clear();

	if (IsDebuggerPresent())
		flags |= AGTR_AC_DEBUGGER;

	char buf[MAX_PATH * 2];
	GetSystemWindowsDirectoryA(buf, sizeof(buf));
	std::string winDir = Lower(buf);
	GetModuleFileNameA(nullptr, buf, sizeof(buf));
	std::string gameDir = Lower(DirOf(buf));
	DWORD tl = GetTempPathA(sizeof(buf), buf);
	std::string tempDir = tl ? Lower(buf) : std::string();
	if (!tempDir.empty() && (tempDir.back() == '\\' || tempDir.back() == '/'))
		tempDir.pop_back();

	HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, GetCurrentProcessId());
	if (snap == INVALID_HANDLE_VALUE)
		return flags | AGTR_AC_SCAN_FAIL;

	MODULEENTRY32 me;
	me.dwSize = sizeof(me);
	for (BOOL ok = Module32First(snap, &me); ok; ok = Module32Next(snap, &me))
	{
		std::string path = Lower(me.szExePath);
		std::string name = BaseOf(path);
		std::string dir = DirOf(path);

		bool inWin = StartsWith(path, winDir + "\\");
		if (inWin)
			continue;

		if (ContainsAny(name, s_SafeAnywhere, sizeof(s_SafeAnywhere) / sizeof(*s_SafeAnywhere)))
			continue;

		if (name == "opengl32.dll")
		{
			flags |= AGTR_AC_OPENGL_PROXY;
			out.push_back({ 'O', name });
			continue;
		}

		if (InList(name, s_ProxyNames, sizeof(s_ProxyNames) / sizeof(*s_ProxyNames)))
		{
			flags |= AGTR_AC_PROXY_DLL;
			out.push_back({ 'P', name });
			continue;
		}

		if (!tempDir.empty() && StartsWith(path, tempDir + "\\"))
		{
			flags |= AGTR_AC_TEMP_MODULE;
			out.push_back({ 'T', name });
			continue;
		}

		bool inGame = StartsWith(path, gameDir + "\\");
		if (inGame)
		{
			// .asi (Miles ses eklentileri) ve bilinen dosyalar normal
			if (name.size() > 4 && name.compare(name.size() - 4, 4, ".asi") == 0)
				continue;
			if (InList(name, s_GameKnown, sizeof(s_GameKnown) / sizeof(*s_GameKnown)))
				continue;
			// oyun klasorunun altindaki mod klasorlerinde (cl_dlls vb.) client.dll normal
			flags |= AGTR_AC_UNKNOWN_GAME;
			out.push_back({ 'G', name });
			continue;
		}

		// Program Files vb. diger yerler: sadece bilgi icin listele
		out.push_back({ 'X', name });
	}
	CloseHandle(snap);

	if (out.size() > 16)
		out.resize(16);
	return flags;
}

#else

#include <cstdio>

int AGTR_AC_ScanPlatform(std::vector<AgtrAcModule> &out)
{
	out.clear();
	int flags = 0;
	// Linux: TracerPid != 0 ise hata ayiklayici bagli
	FILE *f = fopen("/proc/self/status", "r");
	if (f)
	{
		char line[256];
		while (fgets(line, sizeof(line), f))
		{
			int pid = 0;
			if (sscanf(line, "TracerPid: %d", &pid) == 1 && pid != 0)
				flags |= AGTR_AC_DEBUGGER;
		}
		fclose(f);
	}
	return flags;
}

#endif
