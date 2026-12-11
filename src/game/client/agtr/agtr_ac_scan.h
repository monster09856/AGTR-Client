#ifndef AGTR_AC_SCAN_H
#define AGTR_AC_SCAN_H
// Platforma ozel tarama (Windows API burada, PCH disinda derlenir)
#include <string>
#include <vector>

enum EAgtrAcFlag
{
	AGTR_AC_OPENGL_PROXY = (1 << 0), // opengl32.dll sistem disi bir yerden yuklenmis (wallhack)
	AGTR_AC_PROXY_DLL = (1 << 1), // oyun klasorunde proxy dll (d3d9, dinput8, winmm...)
	AGTR_AC_TEMP_MODULE = (1 << 2), // temp/indirilenler klasorunden yuklenmis modul
	AGTR_AC_DEBUGGER = (1 << 3), // hata ayiklayici bagli
	AGTR_AC_CVAR = (1 << 4), // supheli grafik ayari
	AGTR_AC_UNKNOWN_GAME = (1 << 5), // oyun klasorunde tanimadigimiz modul (bilgi)
	AGTR_AC_SCAN_FAIL = (1 << 6), // tarama yapilamadi
};

struct AgtrAcModule
{
	char cls; // P=proxy, O=opengl, T=temp, G=oyun klasoru, X=diger
	std::string name;
};

// Yuklu modulleri tarar, bayraklari dondurur ve supheli modulleri listeler
int AGTR_AC_ScanPlatform(std::vector<AgtrAcModule> &out);

#endif
