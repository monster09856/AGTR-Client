#ifndef OPTIONS_AGTR_PAGE_H
#define OPTIONS_AGTR_PAGE_H
#include <vector>
#include <vgui_controls/PropertyPage.h>

namespace vgui2
{
class Button;
class Label;
}

class CCvarCheckButton;
class CCVarComboBox;

// AGTR sekmeleri icin ortak sayfa: iki sutun basliklar + onay kutulari,
// altta bilgi yazisi ve bir sira buton. Yerlesim kodla yapilir (.res yok).
class CAgtrOptionsPage : public vgui2::PropertyPage
{
public:
	DECLARE_CLASS_SIMPLE(CAgtrOptionsPage, vgui2::PropertyPage);

	CAgtrOptionsPage(vgui2::Panel *parent, const char *name);

	void PerformLayout() override;
	void OnResetData() override;
	void OnApplyChanges() override;

protected:
	struct Row
	{
		vgui2::Label *header = nullptr;
		CCvarCheckButton *check = nullptr;
		vgui2::Label *comboLabel = nullptr; // combo satiri ise
		CCVarComboBox *combo = nullptr;
		int column = 0;
	};

	void AddHeader(int column, const char *text);
	void AddCheck(int column, const char *name, const char *text, const char *cvar, const char *tooltip, bool inverse = false);
	CCVarComboBox *AddCombo(int column, const char *name, const char *label, const char *cvar, const char *tooltip = nullptr);
	void AddButton(const char *name, const char *text, const char *command, const char *tooltip = nullptr);
	void SetInfo(const char *text);
	void SetAllChecks(bool selected);
	void MarkChanged();

	MESSAGE_FUNC(OnComboChanged, "TextChanged");

	std::vector<Row> m_Rows;
	std::vector<vgui2::Button *> m_Buttons;
	vgui2::Label *m_pInfo = nullptr;
};

#endif
