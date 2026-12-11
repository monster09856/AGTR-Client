#ifndef OPTIONS_AGTR_EFFECTS_H
#define OPTIONS_AGTR_EFFECTS_H
#include <vector>
#include <vgui_controls/PropertyPage.h>

namespace vgui2
{
class Button;
class Label;
}

class CCvarCheckButton;

// AGTR "Efektler" sekmesi: kan, duman, patlama, namlu atesi vb. ac/kapa
class CAgtrEffectsSubOptions : public vgui2::PropertyPage
{
public:
	DECLARE_CLASS_SIMPLE(CAgtrEffectsSubOptions, vgui2::PropertyPage);

	CAgtrEffectsSubOptions(vgui2::Panel *parent);

	void PerformLayout() override;
	void OnCommand(const char *cmd) override;
	void OnResetData() override;
	void OnApplyChanges() override;

private:
	struct Row
	{
		vgui2::Label *header = nullptr; // bolum basligi ise
		CCvarCheckButton *check = nullptr; // ayar ise
		int column = 0;
	};

	void AddHeader(int column, const char *text);
	void AddCheck(int column, const char *name, const char *text, const char *cvar, const char *tooltip, bool inverse = false);

	std::vector<Row> m_Rows;
	vgui2::Label *m_pInfo = nullptr;
	vgui2::Button *m_pAllOff = nullptr;
	vgui2::Button *m_pAllOn = nullptr;
};

#endif
