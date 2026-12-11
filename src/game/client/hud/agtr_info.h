#ifndef HUD_AGTR_INFO_H
#define HUD_AGTR_INFO_H
#include "base.h"

// AGTR: tus gostergesi + FPS / ping / saat gostergesi
class CHudAgtrInfo : public CHudElemBase<CHudAgtrInfo>
{
public:
	virtual void Init();
	virtual void VidInit();
	virtual void Draw(float time);

private:
	void DrawKeys();
	void DrawStats();
	void DrawKey(int x, int y, int w, int h, const char *label, bool down);

	int m_iFrames = 0;
	double m_flFpsStart = 0;
	int m_iFps = 0;
};

#endif
