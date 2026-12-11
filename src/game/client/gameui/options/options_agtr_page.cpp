#include <vgui_controls/Label.h>
#include <vgui_controls/Button.h>
#include <vgui_controls/Tooltip.h>
#include <KeyValues.h>
#include "client_vgui.h"
#include "cvar_check_button.h"
#include "cvar_combo_box.h"
#include "options_agtr_page.h"
#include "hud.h"
#include "cl_util.h"

CAgtrOptionsPage::CAgtrOptionsPage(vgui2::Panel *parent, const char *name)
    : BaseClass(parent, name)
{
	SetSize(100, 100); // Silence "parent not sized yet" warning
}

void CAgtrOptionsPage::AddHeader(int column, const char *text)
{
	Row r;
	r.header = new vgui2::Label(this, "", text);
	r.column = column;
	m_Rows.push_back(r);
}

void CAgtrOptionsPage::AddCheck(int column, const char *name, const char *text, const char *cvar, const char *tooltip, bool inverse)
{
	Row r;
	r.check = new CCvarCheckButton(this, name, text, cvar, inverse);
	if (tooltip)
		r.check->GetTooltip()->SetText(tooltip);
	r.column = column;
	m_Rows.push_back(r);
}

CCVarComboBox *CAgtrOptionsPage::AddCombo(int column, const char *name, const char *label, const char *cvar, const char *tooltip)
{
	Row r;
	r.comboLabel = new vgui2::Label(this, "", label);
	r.combo = new CCVarComboBox(this, name, cvar);
	if (tooltip)
		r.combo->GetTooltip()->SetText(tooltip);
	r.column = column;
	m_Rows.push_back(r);
	return r.combo;
}

void CAgtrOptionsPage::OnComboChanged()
{
	MarkChanged();
}

void CAgtrOptionsPage::AddButton(const char *name, const char *text, const char *command, const char *tooltip)
{
	vgui2::Button *b = new vgui2::Button(this, name, text, this, command);
	if (tooltip)
		b->GetTooltip()->SetText(tooltip);
	m_Buttons.push_back(b);
}

void CAgtrOptionsPage::SetInfo(const char *text)
{
	if (!m_pInfo)
		m_pInfo = new vgui2::Label(this, "Info", text);
	else
		m_pInfo->SetText(text);
}

void CAgtrOptionsPage::SetAllChecks(bool selected)
{
	for (Row &r : m_Rows)
	{
		if (r.check)
			r.check->SetSelected(selected);
	}
	MarkChanged();
}

void CAgtrOptionsPage::MarkChanged()
{
	PostActionSignal(new KeyValues("ApplyButtonEnable"));
}

void CAgtrOptionsPage::PerformLayout()
{
	BaseClass::PerformLayout();

	int wide, tall;
	GetSize(wide, tall);

	const int margin = 14;
	const int colWide = (wide - margin * 3) / 2;
	const int rowTall = 20;
	int y[2] = { 10, 10 };

	for (Row &r : m_Rows)
	{
		int x = margin + r.column * (colWide + margin);
		if (r.header)
		{
			if (y[r.column] > 10)
				y[r.column] += 4;
			r.header->SetBounds(x, y[r.column], colWide, rowTall);
		}
		else if (r.combo)
		{
			int labelWide = colWide * 2 / 5;
			r.comboLabel->SetBounds(x + 8, y[r.column] + 2, labelWide - 8, rowTall);
			r.combo->SetBounds(x + labelWide, y[r.column] + 2, colWide - labelWide, rowTall);
			y[r.column] += 4;
		}
		else
		{
			r.check->SetBounds(x + 8, y[r.column], colWide - 8, rowTall);
		}
		y[r.column] += rowTall;
	}

	int bottom = tall - 10;
	if (!m_Buttons.empty())
	{
		const int btnTall = 24;
		const int n = (int)m_Buttons.size();
		const int btnWide = (wide - margin * (n + 1)) / n;
		bottom -= btnTall;
		for (int i = 0; i < n; i++)
			m_Buttons[i]->SetBounds(margin + i * (btnWide + margin), bottom, btnWide, btnTall);
	}

	if (m_pInfo)
		m_pInfo->SetBounds(margin, bottom - 26, wide - margin * 2, 22);
}

void CAgtrOptionsPage::OnResetData()
{
	for (Row &r : m_Rows)
	{
		if (r.check)
			r.check->ResetData();
		if (r.combo)
			r.combo->ResetData();
	}
}

void CAgtrOptionsPage::OnApplyChanges()
{
	for (Row &r : m_Rows)
	{
		if (r.check)
			r.check->ApplyChanges();
		if (r.combo)
			r.combo->ApplyChanges();
	}
}
