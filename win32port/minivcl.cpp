//---------------------------------------------------------------------------
// minivcl.cpp: the Win32 code behind minivcl.h. See that file for what this is and is not.
//---------------------------------------------------------------------------
#include "minivcl.h"
#include <commdlg.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <math.h>
#include <algorithm>
// GDI+ uses min and max, which NOMINMAX keeps out of windows.h.
namespace Gdiplus
{
using std::max;
using std::min;
}
#include <gdiplus.h>

TApplication *Application = new TApplication;

namespace
{
const wchar_t FormClass[] = L"MiniVclForm";
const wchar_t BoxClass[] = L"MiniVclBox";
const wchar_t GridClass[] = L"MiniVclGrid";
// Every window made for a mini-VCL control carries its TControl in this window property.
const wchar_t PropName[] = L"MiniVcl";

HINSTANCE Inst() { return GetModuleHandleW(NULL); }

TControl *ControlOf(HWND h) { return h ? (TControl *)GetPropW(h, PropName) : nullptr; }

bool IsOurClass(HWND h)
{
	wchar_t name[32];
	return h && GetClassNameW(h, name, 32) && wcsncmp(name, L"MiniVcl", 7) == 0;
}

// The text of a Win32 error code, trimmed the way the VCL's SysErrorMessage trims it.
UnicodeString SysErrorMessage(DWORD code)
{
	wchar_t *buf = nullptr;
	DWORD n = FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
		NULL, code, 0, (wchar_t *)&buf, 0, NULL);
	std::wstring s = n ? std::wstring(buf, n) : std::wstring();
	if (buf)
		LocalFree(buf);
	while (!s.empty() && (s.back() <= L' ' || s.back() == L'.'))
		s.pop_back();
	return s;
}

UnicodeString FullPath(const UnicodeString &name)
{
	wchar_t buf[MAX_PATH * 2];
	DWORD n = GetFullPathNameW(name.c_str(), MAX_PATH * 2, buf, NULL);
	return n && n < MAX_PATH * 2 ? UnicodeString(buf) : name;
}

TShiftState KeyShift()
{
	TShiftState s = 0;
	if (GetKeyState(VK_SHIFT) < 0)
		s |= ssShift;
	if (GetKeyState(VK_MENU) < 0)
		s |= ssAlt;
	if (GetKeyState(VK_CONTROL) < 0)
		s |= ssCtrl;
	return s;
}

void PopupAt(TControl *c, TPopupMenu *menu, LPARAM lp)
{
	int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
	if (lp == -1)
	{
		RECT r;
		GetWindowRect(c->FHandle, &r);
		x = r.left;
		y = r.top;
	}
	menu->Popup(c->FHandle, x, y);
}
} // namespace

//---------------------------------------------------------------------------
// Strings
UnicodeString::UnicodeString(const char *p)
{
	if (p && *p)
	{
		int n = MultiByteToWideChar(CP_ACP, 0, p, -1, NULL, 0);
		s.resize(n);
		MultiByteToWideChar(CP_ACP, 0, p, -1, &s[0], n);
		s.resize(n - 1);
	}
}

UnicodeString UnicodeString::SubString(int index, int count) const
{
	if (index < 1)
		index = 1;
	int len = (int)s.size();
	if (index > len || count <= 0)
		return UnicodeString();
	if (count > len - index + 1)
		count = len - index + 1;
	return UnicodeString(s.substr(index - 1, count));
}

UnicodeString &UnicodeString::sprintf(const wchar_t *format, ...)
{
	va_list ap;
	va_start(ap, format);
	int n = _vscwprintf(format, ap);
	va_end(ap);
	if (n < 0)
	{
		s.clear();
		return *this;
	}
	std::vector<wchar_t> buf(n + 1);
	va_start(ap, format);
	_vsnwprintf_s(buf.data(), n + 1, _TRUNCATE, format, ap);
	va_end(ap);
	s.assign(buf.data(), n);
	return *this;
}

// Like the VCL's StrToInt: decimal, or hex after '$', 'x' or '0x'. Hex may use all 32 bits.
int UnicodeString::ToInt() const
{
	const wchar_t *p = s.c_str();
	while (*p == L' ')
		p++;
	bool neg = false;
	if (*p == L'-' || *p == L'+')
		neg = *p++ == L'-';
	bool hex = false;
	if (*p == L'$' || *p == L'x' || *p == L'X')
	{
		hex = true;
		p++;
	}
	else if (p[0] == L'0' && (p[1] == L'x' || p[1] == L'X'))
	{
		hex = true;
		p += 2;
	}
	unsigned long long v = 0;
	int digits = 0;
	bool bad = false;
	for (; *p; p++, digits++)
	{
		int d;
		if (*p >= L'0' && *p <= L'9')
			d = *p - L'0';
		else if (hex && *p >= L'a' && *p <= L'f')
			d = *p - L'a' + 10;
		else if (hex && *p >= L'A' && *p <= L'F')
			d = *p - L'A' + 10;
		else
			break;
		v = v * (hex ? 16 : 10) + d;
		if (v > (hex ? 0xFFFFFFFFull : 0x80000000ull))
			bad = true;
	}
	if (!hex && !neg && v > 0x7FFFFFFFull)
		bad = true;
	if (bad || !digits || *p)
		throw EConvertError(L"'" + *this + L"' is not a valid integer value");
	unsigned int u = (unsigned int)v;
	return neg ? (int)(0u - u) : (int)u;
}

double UnicodeString::ToDouble() const
{
	const wchar_t *p = s.c_str();
	while (*p == L' ')
		p++;
	wchar_t *end = nullptr;
	double d = wcstod(p, &end);
	bool ok = end != p;
	while (end && *end == L' ')
		end++;
	if (!ok || *end)
		throw EConvertError(L"'" + *this + L"' is not a valid floating point value");
	return d;
}

UnicodeString StripHotkey(const UnicodeString &s)
{
	std::wstring out;
	const std::wstring &in = s.str();
	for (size_t i = 0; i < in.size(); i++)
	{
		if (in[i] == L'&')
		{
			if (i + 1 < in.size() && in[i + 1] == L'&')
				out += in[++i];
			continue;
		}
		out += in[i];
	}
	return out;
}

UnicodeString GetCurrentDir()
{
	wchar_t buf[MAX_PATH * 2];
	DWORD n = GetCurrentDirectoryW(MAX_PATH * 2, buf);
	return n && n < MAX_PATH * 2 ? UnicodeString(buf) : UnicodeString();
}

bool SetCurrentDir(const UnicodeString &dir) { return SetCurrentDirectoryW(dir.c_str()) != 0; }

bool FileExists(const UnicodeString &name)
{
	DWORD a = GetFileAttributesW(name.c_str());
	return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

void ShowMessage(const UnicodeString &msg)
{
	MessageBoxW(Application->OwnerWindow(), msg.c_str(), Application->Title.c_str(), MB_OK);
}

//---------------------------------------------------------------------------
// Graphics
COLORREF ColorToRGB(TColor c) { return (c & clSystemColor) ? GetSysColor(c & 0xFF) : (COLORREF)c; }

HBRUSH BrushFor(TColor c)
{
	if (c & clSystemColor)
		return GetSysColorBrush(c & 0xFF);
	static std::map<TColor, HBRUSH> cache;
	HBRUSH &b = cache[c];
	if (!b)
		b = CreateSolidBrush(c);
	return b;
}

HFONT TFont::Handle()
{
	if (!FHandle)
	{
		LOGFONTW lf = {};
		lf.lfHeight = Height;
		lf.lfWeight = (Style & fsBold) ? FW_BOLD : FW_NORMAL;
		lf.lfItalic = (Style & fsItalic) != 0;
		lf.lfUnderline = (Style & fsUnderline) != 0;
		lf.lfStrikeOut = (Style & fsStrikeOut) != 0;
		lf.lfCharSet = (BYTE)Charset;
		lf.lfOutPrecision = OUT_DEFAULT_PRECIS;
		lf.lfClipPrecision = CLIP_DEFAULT_PRECIS;
		lf.lfQuality = DEFAULT_QUALITY;
		lf.lfPitchAndFamily = DEFAULT_PITCH;
		wcsncpy_s(lf.lfFaceName, Name.c_str(), _TRUNCATE);
		FHandle = CreateFontIndirectW(&lf);
	}
	return FHandle;
}

void TCanvas::FrameRect(const TRect &r) { ::FrameRect(Handle, r.rc(), BrushFor(Brush->Color)); }
void TCanvas::FillRect(const TRect &r) { ::FillRect(Handle, r.rc(), BrushFor(Brush->Color)); }

//---------------------------------------------------------------------------
// Window procedures

// Native controls (EDIT, BUTTON, ...) are subclassed with this.
LRESULT CALLBACK NativeProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	TControl *c = ControlOf(h);
	if (!c || !c->FOldProc)
		return DefWindowProcW(h, msg, wp, lp);
	if (msg == WM_NCDESTROY)
	{
		WNDPROC old = c->FOldProc;
		RemovePropW(h, PropName);
		SetWindowLongPtrW(h, GWLP_WNDPROC, (LONG_PTR)old);
		c->FHandle = NULL;
		c->FOldProc = nullptr;
		return CallWindowProcW(old, h, msg, wp, lp);
	}
	return c->NativeMessage(msg, wp, lp);
}

// Forms, group boxes and grids use this, through TWinControl::WndProc.
static LRESULT CALLBACK ContainerProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	TWinControl *w;
	if (msg == WM_NCCREATE)
	{
		w = (TWinControl *)((CREATESTRUCTW *)lp)->lpCreateParams;
		SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)w);
		if (w)
			w->FHandle = h;
	}
	else
		w = (TWinControl *)GetWindowLongPtrW(h, GWLP_USERDATA);
	if (!w)
		return DefWindowProcW(h, msg, wp, lp);
	if (msg == WM_NCDESTROY)
	{
		SetWindowLongPtrW(h, GWLP_USERDATA, 0);
		RemovePropW(h, PropName);
		w->FHandle = NULL;
		return DefWindowProcW(h, msg, wp, lp);
	}
	return w->WndProc(msg, wp, lp);
}

//---------------------------------------------------------------------------
// TControl
HWND TControl::MakeWindow(const wchar_t *cls, const wchar_t *text, DWORD style, DWORD exStyle)
{
	bool ours = wcsncmp(cls, L"MiniVcl", 7) == 0;
	style |= WS_CHILD | WS_CLIPSIBLINGS;
	if (Visible)
		style |= WS_VISIBLE;
	if (!Enabled)
		style |= WS_DISABLED;
	if (TabStop && CanFocus())
		style |= WS_TABSTOP;
	HWND h = CreateWindowExW(exStyle, cls, text, style, Left, Top, Width, Height, FParent ? FParent->FHandle : NULL,
		NULL, Inst(), ours ? dynamic_cast<TWinControl *>(this) : nullptr);
	if (!h)
		return NULL;
	FHandle = h;
	SetPropW(h, PropName, (HANDLE)this);
	if (!ours)
		FOldProc = (WNDPROC)SetWindowLongPtrW(h, GWLP_WNDPROC, (LONG_PTR)NativeProc);
	SendMessageW(h, WM_SETFONT, (WPARAM)EffFont()->Handle(), FALSE);
	return h;
}

LRESULT TControl::CallOld(UINT msg, WPARAM wp, LPARAM lp) { return CallWindowProcW(FOldProc, FHandle, msg, wp, lp); }

LRESULT TControl::NativeMessage(UINT msg, WPARAM wp, LPARAM lp)
{
	switch (msg)
	{
	case WM_CONTEXTMENU:
		if (PopupMenu)
		{
			PopupAt(this, PopupMenu, lp);
			return 0;
		}
		break;
	case WM_SETCURSOR:
		if (Cursor == crHandPoint && LOWORD(lp) == HTCLIENT)
		{
			SetCursor(LoadCursor(NULL, IDC_HAND));
			return TRUE;
		}
		break;
	}
	return CallOld(msg, wp, lp);
}

void TControl::SetParentComponent(TComponent *parent) { SetParent(dynamic_cast<TWinControl *>(parent)); }

void TControl::SetParent(TWinControl *parent)
{
	if (parent == FParent)
		return;
	if (FHandle)
	{
		// Like the VCL, take the focus away from a control that is leaving its window.
		HWND focus = GetFocus();
		if (focus && (focus == FHandle || IsChild(FHandle, focus)))
			::SetFocus(GetAncestor(FHandle, GA_ROOT));
	}
	if (FParent)
	{
		auto &v = FParent->FControls;
		v.erase(std::remove(v.begin(), v.end(), this), v.end());
	}
	FParent = parent;
	if (parent)
		parent->FControls.push_back(this);
	if (FHandle && parent && parent->FHandle)
	{
		::SetParent(FHandle, parent->FHandle);
		SetWindowPos(FHandle, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
		RedrawWindow(FHandle, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
	}
	else if (!FHandle && parent && parent->FHandle)
		CreateHandle();
}

UnicodeString TControl::GetCaption() { return FCaption; }

void TControl::SetCaption(const UnicodeString &s)
{
	FCaption = s;
	if (FHandle)
		SetWindowTextW(FHandle, s.c_str());
}

TColor TControl::EffColor() { return ParentColor && FParent ? FParent->EffColor() : FColor; }
TFont *TControl::EffFont() { return ParentFont && FParent ? FParent->EffFont() : Font; }

void TControl::CreateHandle()
{
	if (FHandle)
		return;
	bool form = dynamic_cast<TForm *>(this) != nullptr;
	if (!form && !(FParent && FParent->FHandle))
		return;
	CreateWnd();
	// Later controls sit above earlier ones, as in the VCL.
	if (FHandle && !form)
		SetWindowPos(FHandle, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

HBRUSH TControl::CtlColor(HDC dc, UINT msg)
{
	SetTextColor(dc, ColorToRGB(EffFont()->Color));
	SetBkColor(dc, ColorToRGB(EffColor()));
	return BrushFor(EffColor());
}

void TControl::Click() { Fire(OnClick, (TObject *)this); }

void TControl::BringToFront()
{
	if (FParent)
	{
		auto &v = FParent->FControls;
		v.erase(std::remove(v.begin(), v.end(), this), v.end());
		v.push_back(this);
	}
	if (FHandle)
	{
		SetWindowPos(FHandle, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
		RedrawWindow(FHandle, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
	}
}

void TControl::Refresh()
{
	if (FHandle)
		RedrawWindow(FHandle, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

void TControl::SetFocus()
{
	if (HWND h = FocusWindow())
		::SetFocus(h);
}

void TControl::SetBounds(int l, int t, int w, int h)
{
	Left = l;
	Top = t;
	Width = w;
	Height = h;
	if (FHandle)
		MoveWindow(FHandle, l, t, w, h, TRUE);
}

void TControl::Loaded() { FLoading = false; }

//---------------------------------------------------------------------------
// TWinControl
void TWinControl::CreateHandle()
{
	TControl::CreateHandle();
	if (FHandle)
		for (TControl *c : std::vector<TControl *>(FControls))
			c->CreateHandle();
}

LRESULT TWinControl::WndProc(UINT msg, WPARAM wp, LPARAM lp)
{
	switch (msg)
	{
	case WM_COMMAND:
		if (lp)
		{
			if (TControl *c = ControlOf((HWND)lp))
			{
				c->Command(HIWORD(wp), LOWORD(wp));
				return 0;
			}
		}
		else if (HIWORD(wp) == 0)
		{
			if (TMenuItem *m = TMenuItem::FindById(LOWORD(wp)))
			{
				m->Click();
				return 0;
			}
		}
		break;
	case WM_DRAWITEM:
		if (TControl *c = ControlOf(((DRAWITEMSTRUCT *)lp)->hwndItem))
		{
			c->DrawItem((DRAWITEMSTRUCT *)lp);
			return TRUE;
		}
		break;
	case WM_CTLCOLORSTATIC:
	case WM_CTLCOLOREDIT:
	case WM_CTLCOLORBTN:
	case WM_CTLCOLORLISTBOX:
	{
		TControl *c = ControlOf((HWND)lp);
		if (!c) // the edit inside a combo box, or a grid's in-place editor
			c = ControlOf(::GetParent((HWND)lp));
		if (c)
			return (LRESULT)c->CtlColor((HDC)wp, msg);
		break;
	}
	case WM_ERASEBKGND:
	{
		RECT r;
		GetClientRect(FHandle, &r);
		::FillRect((HDC)wp, &r, BrushFor(EffColor()));
		return 1;
	}
	case WM_CONTEXTMENU:
		if (PopupMenu && (HWND)wp == FHandle)
		{
			PopupAt(this, PopupMenu, lp);
			return 0;
		}
		break;
	case WM_SETCURSOR:
		if (Cursor == crHandPoint && (HWND)wp == FHandle && LOWORD(lp) == HTCLIENT)
		{
			SetCursor(LoadCursor(NULL, IDC_HAND));
			return TRUE;
		}
		break;
	}
	return DefWindowProcW(FHandle, msg, wp, lp);
}

void TWinControl::TabList(std::vector<TControl *> &out)
{
	std::vector<TControl *> kids(FControls);
	std::stable_sort(kids.begin(), kids.end(), [](TControl *a, TControl *b) { return a->TabOrder < b->TabOrder; });
	for (TControl *c : kids)
	{
		if (!c->FHandle || !IsWindowVisible(c->FHandle) || !IsWindowEnabled(c->FHandle))
			continue;
		if (c->CanFocus())
		{
			if (c->TabStop)
				out.push_back(c);
		}
		else if (TWinControl *w = dynamic_cast<TWinControl *>(c))
			w->TabList(out);
	}
}

void TWinControl::LoadedAll()
{
	Loaded();
	for (TControl *c : FControls)
		if (TWinControl *w = dynamic_cast<TWinControl *>(c))
			w->LoadedAll();
		else
			c->Loaded();
}

//---------------------------------------------------------------------------
// TGroupBox
void TGroupBox::CreateWnd() { MakeWindow(BoxClass, FCaption.c_str(), WS_CLIPCHILDREN, 0); }

void TGroupBox::SetCaption(const UnicodeString &s)
{
	FCaption = s;
	if (FHandle)
		InvalidateRect(FHandle, NULL, TRUE);
}

void TGroupBox::PaintFrame(HDC dc)
{
	HGDIOBJ oldFont = SelectObject(dc, EffFont()->Handle());
	TEXTMETRICW tm;
	GetTextMetricsW(dc, &tm);
	RECT r;
	GetClientRect(FHandle, &r);
	// The VCL puts the line one pixel above half the text height.
	r.top += tm.tmHeight / 2 - 1;
	DrawEdge(dc, &r, EDGE_ETCHED, BF_RECT);
	if (!FCaption.IsEmpty())
	{
		RECT t = {8, 0, 0, tm.tmHeight};
		DrawTextW(dc, FCaption.c_str(), -1, &t, DT_CALCRECT | DT_SINGLELINE);
		SetBkMode(dc, OPAQUE);
		SetBkColor(dc, ColorToRGB(EffColor()));
		SetTextColor(dc, ColorToRGB(EffFont()->Color));
		DrawTextW(dc, FCaption.c_str(), -1, &t, DT_SINGLELINE);
	}
	SelectObject(dc, oldFont);
}

LRESULT TGroupBox::WndProc(UINT msg, WPARAM wp, LPARAM lp)
{
	if (msg == WM_PAINT)
	{
		PAINTSTRUCT ps;
		HDC dc = BeginPaint(FHandle, &ps);
		PaintFrame(dc);
		EndPaint(FHandle, &ps);
		return 0;
	}
	return TWinControl::WndProc(msg, wp, lp);
}

//---------------------------------------------------------------------------
// TRadioGroup
void TRadioGroup::CreateWnd()
{
	TGroupBox::CreateWnd();
	if (!FHandle)
		return;
	for (int i = 0; i < Items->Count; i++)
	{
		HWND b = CreateWindowExW(0, L"BUTTON", Items->Get(i).c_str(),
			WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | BS_AUTORADIOBUTTON | (i == 0 ? WS_GROUP | WS_TABSTOP : 0), 0, 0, 0,
			0, FHandle, (HMENU)(INT_PTR)(i + 1), Inst(), NULL);
		// The buttons' notifications and colors are this group's.
		SetPropW(b, PropName, (HANDLE)this);
		SendMessageW(b, WM_SETFONT, (WPARAM)EffFont()->Handle(), FALSE);
		SendMessageW(b, BM_SETCHECK, i == FItemIndex ? BST_CHECKED : BST_UNCHECKED, 0);
		FButtons.push_back(b);
	}
	Arrange();
}

// The VCL's TCustomRadioGroup.ArrangeButtons layout.
void TRadioGroup::Arrange()
{
	int n = (int)FButtons.size();
	if (!n)
		return;
	HDC dc = GetDC(NULL);
	HGDIOBJ old = SelectObject(dc, EffFont()->Handle());
	TEXTMETRICW tm;
	GetTextMetricsW(dc, &tm);
	SelectObject(dc, old);
	ReleaseDC(NULL, dc);
	int cols = Columns < 1 ? 1 : Columns;
	int perCol = (n + cols - 1) / cols;
	int buttonWidth = (Width - 10) / cols;
	int i = Height - tm.tmHeight - 5;
	int buttonHeight = i / perCol;
	int topMargin = tm.tmHeight + 1 + (i % perCol) / 2;
	for (int k = 0; k < n; k++)
		MoveWindow(FButtons[k], (k / perCol) * buttonWidth + 8, (k % perCol) * buttonHeight + topMargin, buttonWidth,
			buttonHeight, TRUE);
}

void TRadioGroup::SetItemIndex(int i)
{
	bool changed = i != FItemIndex;
	FItemIndex = i;
	for (int k = 0; k < (int)FButtons.size(); k++)
		SendMessageW(FButtons[k], BM_SETCHECK, k == i ? BST_CHECKED : BST_UNCHECKED, 0);
	if (changed && !FLoading)
		Click();
}

void TRadioGroup::Command(WORD code, WORD id)
{
	if (code != BN_CLICKED)
		return;
	int i = id - 1;
	if (i != FItemIndex)
	{
		FItemIndex = i;
		if (!FLoading)
			Click();
	}
}

HBRUSH TRadioGroup::CtlColor(HDC dc, UINT msg) { return TGroupBox::CtlColor(dc, msg); }

HWND TRadioGroup::FocusWindow()
{
	if (FButtons.empty())
		return FHandle;
	return FItemIndex >= 0 && FItemIndex < (int)FButtons.size() ? FButtons[FItemIndex] : FButtons[0];
}

//---------------------------------------------------------------------------
// TLabel
void TLabel::AdjustBounds()
{
	if (!AutoSize)
		return;
	UnicodeString text = FCaption.IsEmpty() ? UnicodeString(L" ") : FCaption;
	HDC dc = GetDC(NULL);
	HGDIOBJ old = SelectObject(dc, EffFont()->Handle());
	RECT r = {0, 0, 0, 0};
	DrawTextW(dc, text.c_str(), -1, &r, DT_CALCRECT | DT_SINGLELINE | DT_EXPANDTABS);
	SelectObject(dc, old);
	ReleaseDC(NULL, dc);
	int w = r.right - r.left, h = r.bottom - r.top;
	if (Alignment == taRightJustify)
		Left += Width - w;
	Width = w;
	Height = h;
	if (FHandle)
		MoveWindow(FHandle, Left, Top, Width, Height, TRUE);
}

void TLabel::CreateWnd()
{
	AdjustBounds();
	DWORD align = Alignment == taCenter ? SS_CENTER : Alignment == taRightJustify ? SS_RIGHT : SS_LEFT;
	MakeWindow(L"STATIC", FCaption.c_str(), align, 0);
}

void TLabel::SetCaption(const UnicodeString &s)
{
	FCaption = s;
	if (!FLoading)
		AdjustBounds();
	if (FHandle)
		SetWindowTextW(FHandle, s.c_str());
}

//---------------------------------------------------------------------------
// TEdit
void TEdit::CreateWnd()
{
	DWORD style = ES_AUTOHSCROLL;
	if (CharCase == ecUpperCase)
		style |= ES_UPPERCASE;
	else if (CharCase == ecLowerCase)
		style |= ES_LOWERCASE;
	if (MakeWindow(L"EDIT", FText.c_str(), style, WS_EX_CLIENTEDGE) && MaxLength > 0)
		SendMessageW(FHandle, EM_LIMITTEXT, MaxLength, 0);
}

LRESULT TEdit::NativeMessage(UINT msg, WPARAM wp, LPARAM lp)
{
	switch (msg)
	{
	case WM_KEYUP:
		if (OnKeyUp)
		{
			WORD key = (WORD)wp;
			Fire(OnKeyUp, (TObject *)this, key, KeyShift());
			if (!key || !FHandle)
				return 0;
		}
		break;
	case WM_CHAR:
		// A single-line edit beeps on Enter and Esc when no dialog manager takes them; the VCL's edits do not.
		if (!(GetWindowLongW(FHandle, GWL_STYLE) & ES_MULTILINE) && (wp == L'\r' || wp == L'\n' || wp == 27))
			return 0;
		break;
	}
	return TControl::NativeMessage(msg, wp, lp);
}

UnicodeString TEdit::GetText()
{
	if (!FHandle)
		return FText;
	int n = GetWindowTextLengthW(FHandle);
	std::wstring s(n + 1, L'\0');
	n = GetWindowTextW(FHandle, &s[0], n + 1);
	s.resize(n);
	return s;
}

void TEdit::SetText(const UnicodeString &s)
{
	FText = s;
	if (FHandle)
		SetWindowTextW(FHandle, s.c_str());
}

void TEdit::Command(WORD code, WORD id)
{
	if (code == EN_CHANGE && !FLoading)
		Fire(OnChange, (TObject *)this);
	// AutoSelect, on by default in the VCL: a single-line edit selects all of its text when it gets the focus
	// other than by a mouse click.
	if (code == EN_SETFOCUS && !(GetWindowLongW(FHandle, GWL_STYLE) & ES_MULTILINE) && GetKeyState(VK_LBUTTON) >= 0)
		SendMessageW(FHandle, EM_SETSEL, 0, -1);
}

//---------------------------------------------------------------------------
// TMemo
void TMemo::CreateWnd()
{
	DWORD style = ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN;
	if (!WordWrap)
		style |= ES_AUTOHSCROLL;
	if (ScrollBars == ssVertical || ScrollBars == ssBoth)
		style |= WS_VSCROLL;
	if (ScrollBars == ssHorizontal || ScrollBars == ssBoth)
		style |= WS_HSCROLL;
	if (MakeWindow(L"EDIT", FText.c_str(), style, WS_EX_CLIENTEDGE))
		SendMessageW(FHandle, EM_SETLIMITTEXT, 0, 0);
}

// The VCL's TMemoStrings.Insert at the end: after the last line if the text ends in a line break, otherwise on
// a new line.
int TMemo::TMemoLines::Add(const UnicodeString &s)
{
	HWND h = Memo->FHandle;
	if (!h)
	{
		std::wstring t = Memo->FText.str();
		if (!t.empty() && t.back() != L'\n')
			Memo->FText = UnicodeString(t) + L"\r\n" + s;
		else
			Memo->FText = UnicodeString(t) + s + L"\r\n";
		return GetCount() - 1;
	}
	int lines = (int)SendMessageW(h, EM_GETLINECOUNT, 0, 0);
	int start = (int)SendMessageW(h, EM_LINEINDEX, lines - 1, 0);
	int lastLen = (int)SendMessageW(h, EM_LINELENGTH, start, 0);
	UnicodeString line = lastLen == 0 ? s + L"\r\n" : L"\r\n" + s;
	int end = GetWindowTextLengthW(h);
	SendMessageW(h, EM_SETSEL, end, end);
	SendMessageW(h, EM_REPLACESEL, FALSE, (LPARAM)line.c_str());
	return GetCount() - 1;
}

void TMemo::TMemoLines::Clear() { Memo->SetText(L""); }

int TMemo::TMemoLines::GetCount()
{
	HWND h = Memo->FHandle;
	if (!h)
	{
		const std::wstring &t = Memo->FText.str();
		int n = 0;
		for (wchar_t ch : t)
			n += ch == L'\n';
		return n + (!t.empty() && t.back() != L'\n');
	}
	int n = (int)SendMessageW(h, EM_GETLINECOUNT, 0, 0);
	if (SendMessageW(h, EM_LINELENGTH, SendMessageW(h, EM_LINEINDEX, n - 1, 0), 0) == 0)
		n--;
	return n;
}

UnicodeString TMemo::TMemoLines::Get(int index)
{
	HWND h = Memo->FHandle;
	if (!h)
	{
		const std::wstring &t = Memo->FText.str();
		size_t pos = 0;
		for (int i = 0; i < index && pos != std::wstring::npos; i++)
			pos = t.find(L'\n', pos) == std::wstring::npos ? std::wstring::npos : t.find(L'\n', pos) + 1;
		if (pos == std::wstring::npos || pos >= t.size())
			return UnicodeString();
		size_t e = t.find(L'\n', pos);
		std::wstring line = t.substr(pos, e == std::wstring::npos ? std::wstring::npos : e - pos);
		if (!line.empty() && line.back() == L'\r')
			line.pop_back();
		return line;
	}
	int start = (int)SendMessageW(h, EM_LINEINDEX, index, 0);
	if (start < 0)
		return UnicodeString();
	int len = (int)SendMessageW(h, EM_LINELENGTH, start, 0);
	std::wstring buf(len + 2, L'\0');
	*(WORD *)&buf[0] = (WORD)(len + 1);
	int n = (int)SendMessageW(h, EM_GETLINE, index, (LPARAM)&buf[0]);
	buf.resize(n);
	return buf;
}

//---------------------------------------------------------------------------
// TButton: drawn like a TMS TAdvGlowButton (GDI+) with the Appearance colours the original's forms set.
namespace
{
Gdiplus::Color GdiColor(TColor c)
{
	COLORREF rgb = ColorToRGB(c);
	return Gdiplus::Color(255, GetRValue(rgb), GetGValue(rgb), GetBValue(rgb));
}

// A rounded rectangle with its own corner radius at the top and at the bottom.
void AddRoundRect(Gdiplus::GraphicsPath &p, float x, float y, float w, float h, float top, float bottom)
{
	p.AddArc(x, y, 2 * top, 2 * top, 180, 90);
	p.AddArc(x + w - 2 * top, y, 2 * top, 2 * top, 270, 90);
	p.AddArc(x + w - 2 * bottom, y + h - 2 * bottom, 2 * bottom, 2 * bottom, 0, 90);
	p.AddArc(x, y + h - 2 * bottom, 2 * bottom, 2 * bottom, 90, 90);
	p.CloseFigure();
}

struct TGlowLook
{
	TColor Color, ColorTo, ColorMirror, ColorMirrorTo, Border;
};

enum { gsNormal, gsHot, gsDown, gsDisabled };

// Normal, hot (the mouse is over it), down and disabled.
const TGlowLook GlowLook[4] = {
	{clWhite, clWhite, clSilver, clWhite, clSilver},
	{(TColor)16117985, (TColor)16372402, (TColor)16107693, (TColor)16775412, clBlue},
	{(TColor)16111818, (TColor)16367008, (TColor)16102556, (TColor)16768988, clNavy},
	{(TColor)15921906, (TColor)15921906, (TColor)11974326, (TColor)15921906, clGray},
};
const float GlowTopRadius = 3, GlowBottomRadius = 1;

// The upper half runs from Color to ColorTo; the lower half from ColorMirrorTo at the middle to ColorMirror at the
// bottom; then a one-pixel antialiased border. GDI+ puts pixel centres on whole coordinates, as in the original.
void PaintGlow(HDC dc, int w, int h, const TGlowLook &look, TColor back)
{
	RECT r = {0, 0, w, h};
	::FillRect(dc, &r, BrushFor(back));
	Gdiplus::Graphics g(dc);
	g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
	Gdiplus::GraphicsPath path;
	AddRoundRect(path, 0, 0, (float)(w - 1), (float)(h - 1), GlowTopRadius, GlowBottomRadius);
	int mid = h / 2;
	{
		g.SetClip(Gdiplus::RectF(-1, -1, (float)w + 2, mid + 1.5f));
		Gdiplus::LinearGradientBrush b(Gdiplus::PointF(0, 0), Gdiplus::PointF(0, (float)mid), GdiColor(look.Color),
			GdiColor(look.ColorTo));
		b.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
		g.FillPath(&b, &path);
	}
	{
		g.SetClip(Gdiplus::RectF(-1, mid + 0.5f, (float)w + 2, (float)h));
		Gdiplus::LinearGradientBrush b(Gdiplus::PointF(0, (float)(mid - 1)), Gdiplus::PointF(0, (float)h),
			GdiColor(look.ColorMirrorTo), GdiColor(look.ColorMirror));
		b.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
		g.FillPath(&b, &path);
	}
	g.ResetClip();
	Gdiplus::Pen pen(GdiColor(look.Border), 1);
	g.DrawPath(&pen, &path);
}
} // namespace

void TButton::CreateWnd() { MakeWindow(L"BUTTON", FCaption.c_str(), BS_OWNERDRAW, 0); }

// The original's captions are ClearType text in the outline font that stands in for "MS Sans Serif".
HFONT TButton::CaptionFont()
{
	if (!FCaptionFont)
	{
		LOGFONTW lf = {};
		GetObjectW(EffFont()->Handle(), sizeof lf, &lf);
		if (_wcsicmp(lf.lfFaceName, L"MS Sans Serif") == 0)
			wcscpy_s(lf.lfFaceName, L"Microsoft Sans Serif");
		lf.lfQuality = CLEARTYPE_QUALITY;
		FCaptionFont = CreateFontIndirectW(&lf);
	}
	return FCaptionFont;
}

void TButton::DrawItem(DRAWITEMSTRUCT *dis)
{
	int w = dis->rcItem.right - dis->rcItem.left, h = dis->rcItem.bottom - dis->rcItem.top;
	if (w <= 0 || h <= 0)
		return;
	UINT st = dis->itemState;
	int state = (st & ODS_DISABLED) ? gsDisabled : (st & ODS_SELECTED) ? gsDown : FHot ? gsHot : gsNormal;
	HDC mem = CreateCompatibleDC(dis->hDC);
	HBITMAP bmp = CreateCompatibleBitmap(dis->hDC, w, h);
	HGDIOBJ oldBmp = SelectObject(mem, bmp);
	PaintGlow(mem, w, h, GlowLook[state], FParent ? FParent->EffColor() : clBtnFace);
	{
		// GDI+ text, centred, as the original lays it out (its captions sit one pixel right of centre).
		Gdiplus::Graphics g(mem);
		g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
		Gdiplus::Font font(mem, CaptionFont());
		Gdiplus::SolidBrush brush(GdiColor(state == gsDisabled ? clGray : EffFont()->Color));
		Gdiplus::StringFormat fmt;
		fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
		fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
		g.DrawString(FCaption.c_str(), -1, &font, Gdiplus::RectF(1, 0, (float)w, (float)h), &fmt, &brush);
	}
	if ((st & ODS_FOCUS) && !(st & ODS_NOFOCUSRECT))
	{
		RECT f = {3, 3, w - 3, h - 3};
		DrawFocusRect(mem, &f);
	}
	BitBlt(dis->hDC, dis->rcItem.left, dis->rcItem.top, w, h, mem, 0, 0, SRCCOPY);
	SelectObject(mem, oldBmp);
	DeleteObject(bmp);
	DeleteDC(mem);
}

LRESULT TButton::NativeMessage(UINT msg, WPARAM wp, LPARAM lp)
{
	switch (msg)
	{
	case WM_ERASEBKGND:
		return 1; // DrawItem paints all of it
	case WM_LBUTTONDBLCLK:
		// An owner-drawn button reports a quick second click as BN_DOUBLECLICKED; make it a click, as TButton does.
		return TControl::NativeMessage(WM_LBUTTONDOWN, wp, lp);
	case WM_MOUSEMOVE:
		if (!FHot)
		{
			FHot = true;
			TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, FHandle, 0};
			TrackMouseEvent(&t);
			InvalidateRect(FHandle, NULL, FALSE);
		}
		break;
	case WM_MOUSELEAVE:
		FHot = false;
		InvalidateRect(FHandle, NULL, FALSE);
		break;
	case WM_SETTEXT:
	case WM_ENABLE:
	{
		LRESULT res = TControl::NativeMessage(msg, wp, lp);
		InvalidateRect(FHandle, NULL, FALSE);
		return res;
	}
	}
	return TControl::NativeMessage(msg, wp, lp);
}

void TButton::Command(WORD code, WORD id)
{
	if (code == BN_CLICKED)
		Click();
}

//---------------------------------------------------------------------------
// TCheckBox

void TCheckBox::CreateWnd()
{
	if (MakeWindow(L"BUTTON", FCaption.c_str(), BS_AUTOCHECKBOX, 0))
		SendMessageW(FHandle, BM_SETCHECK, FChecked ? BST_CHECKED : BST_UNCHECKED, 0);
}

bool TCheckBox::GetChecked()
{
	if (FHandle)
		FChecked = SendMessageW(FHandle, BM_GETCHECK, 0, 0) == BST_CHECKED;
	return FChecked;
}

void TCheckBox::SetChecked(bool v)
{
	bool changed = v != GetChecked();
	FChecked = v;
	if (FHandle)
		SendMessageW(FHandle, BM_SETCHECK, v ? BST_CHECKED : BST_UNCHECKED, 0);
	// The VCL fires OnClick when Checked changes in code too.
	if (changed && !FLoading)
		Click();
}

void TCheckBox::Command(WORD code, WORD id)
{
	if (code == BN_CLICKED)
	{
		GetChecked();
		Click();
	}
}

//---------------------------------------------------------------------------
// TComboBox
void TComboBox::CreateWnd()
{
	DWORD style = WS_VSCROLL | CBS_AUTOHSCROLL;
	style |= Style == csSimple ? CBS_SIMPLE : Style == csDropDownList ? CBS_DROPDOWNLIST : CBS_DROPDOWN;
	int h = Height;
	int n = Items->Count;
	if (Style != csSimple)
		Height += ItemHeight * std::min(std::max(n, 1), 8) + 2; // room for the drop-down list
	HWND w = MakeWindow(L"COMBOBOX", L"", style, 0);
	Height = h;
	if (!w)
		return;
	for (int i = 0; i < n; i++)
		SendMessageW(w, CB_ADDSTRING, 0, (LPARAM)Items->Get(i).c_str());
	if (FItemIndex >= 0)
		SendMessageW(w, CB_SETCURSEL, FItemIndex, 0);
	else if (!FText.IsEmpty())
		SetWindowTextW(w, FText.c_str());
}

int TComboBox::GetItemIndex() { return FHandle ? (int)SendMessageW(FHandle, CB_GETCURSEL, 0, 0) : FItemIndex; }

void TComboBox::SetItemIndex(int i)
{
	FItemIndex = i;
	if (FHandle)
		SendMessageW(FHandle, CB_SETCURSEL, i, 0);
}

UnicodeString TComboBox::GetText()
{
	if (!FHandle)
		return FItemIndex >= 0 && FItemIndex < Items->Count ? Items->Get(FItemIndex) : FText;
	int n = GetWindowTextLengthW(FHandle);
	std::wstring s(n + 1, L'\0');
	n = GetWindowTextW(FHandle, &s[0], n + 1);
	s.resize(n);
	return s;
}

void TComboBox::SetText(const UnicodeString &s)
{
	FText = s;
	if (FHandle)
		SetWindowTextW(FHandle, s.c_str());
}

//---------------------------------------------------------------------------
// TProgressBar: drawn like the TMS TAdvProgressBar the original used (smooth, level 0 colours only, border shown).
void TProgressBar::CreateWnd() { MakeWindow(L"STATIC", L"", 0, 0); }

void TProgressBar::Changed()
{
	if (FHandle)
	{
		InvalidateRect(FHandle, NULL, FALSE);
		UpdateWindow(FHandle);
	}
}

void TProgressBar::SetMin(int v)
{
	FMin = v;
	Changed();
}

void TProgressBar::SetMax(int v)
{
	FMax = v;
	Changed();
}

void TProgressBar::SetPosition(int v)
{
	v = v < FMin ? FMin : v > FMax ? FMax : v;
	if (v == FPosition)
		return;
	FPosition = v;
	Changed();
}

// A gray border with two-pixel cut corners, a white inner line and background, the bar in clLime fading to
// Level0ColorTo (0xE1FFE1) towards its top and bottom, and the percentage in black Verdana over it.
void TProgressBar::Paint(HDC dc)
{
	RECT cr;
	GetClientRect(FHandle, &cr);
	int w = cr.right, h = cr.bottom;
	if (w <= 0 || h <= 0)
		return;
	HDC mem = CreateCompatibleDC(dc);
	HBITMAP bmp = CreateCompatibleBitmap(dc, w, h);
	HGDIOBJ oldBmp = SelectObject(mem, bmp);
	::FillRect(mem, &cr, BrushFor(FParent ? FParent->EffColor() : clBtnFace));
	RECT in = {1, 1, w - 1, h - 1};
	::FillRect(mem, &in, BrushFor(clWhite));
	HBRUSH border = BrushFor(clGray);
	RECT lines[4] = {{2, 0, w - 2, 1}, {2, h - 1, w - 2, h}, {0, 2, 1, h - 2}, {w - 1, 2, w, h - 2}};
	for (RECT &l : lines)
		::FillRect(mem, &l, border);
	COLORREF gray = ColorToRGB(clGray);
	SetPixel(mem, 1, 1, gray);
	SetPixel(mem, w - 2, 1, gray);
	SetPixel(mem, 1, h - 2, gray);
	SetPixel(mem, w - 2, h - 2, gray);
	int range = FMax - FMin;
	int fill = range > 0 ? (int)((long long)(w - 4) * (FPosition - FMin) / range) : 0;
	if (fill > 0)
	{
		double centre = h / 2.0 + 0.2, half = (h - 4) / 2.0;
		for (int y = 2; y < h - 2; y++)
		{
			double t = half > 0 ? std::min(1.0, fabs(y + 0.5 - centre) / half) : 0;
			int c = (int)(0xE1 * t + 0.5);
			HBRUSH b = CreateSolidBrush(RGB(c, 0xFF, c));
			RECT row = {2, y, 2 + fill, y + 1};
			::FillRect(mem, &row, b);
			DeleteObject(b);
		}
	}
	if (!FTextFont)
	{
		LOGFONTW lf = {};
		lf.lfHeight = -13;
		lf.lfWeight = FW_NORMAL;
		lf.lfCharSet = DEFAULT_CHARSET;
		wcscpy_s(lf.lfFaceName, L"Verdana");
		FTextFont = CreateFontIndirectW(&lf);
	}
	wchar_t text[16];
	swprintf_s(text, L"%d%%", range > 0 ? (int)((long long)(FPosition - FMin) * 100 / range) : 0);
	HGDIOBJ oldFont = SelectObject(mem, FTextFont);
	SetBkMode(mem, TRANSPARENT);
	SetTextColor(mem, RGB(0, 0, 0));
	RECT tr = {2, 0, w, h}; // the original's text sits one pixel right of centre
	DrawTextW(mem, text, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
	SelectObject(mem, oldFont);
	BitBlt(dc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
	SelectObject(mem, oldBmp);
	DeleteObject(bmp);
	DeleteDC(mem);
}

LRESULT TProgressBar::NativeMessage(UINT msg, WPARAM wp, LPARAM lp)
{
	switch (msg)
	{
	case WM_ERASEBKGND:
		return 1;
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC dc = BeginPaint(FHandle, &ps);
		Paint(dc);
		EndPaint(FHandle, &ps);
		return 0;
	}
	case WM_PRINTCLIENT:
		Paint((HDC)wp);
		return 0;
	}
	return TControl::NativeMessage(msg, wp, lp);
}

//---------------------------------------------------------------------------
// TStringGrid: a classic VCL-looking string grid with vertical scrolling and an in-place editor.
void TStringGrid::CreateWnd()
{
	FTopRow = FixedRows;
	FCol = FixedCols;
	FRow = FixedRows;
	if (!MakeWindow(GridClass, L"", WS_CLIPCHILDREN, WS_EX_CLIENTEDGE))
		return;
	UpdateScroll();
	if ((Options & goEditing) && (Options & goAlwaysShowEditor))
		ShowEditor(true);
}

UnicodeString TStringGrid::GetCell(int c, int r)
{
	auto it = FCells.find(std::make_pair(c, r));
	return it == FCells.end() ? UnicodeString() : it->second;
}

void TStringGrid::SetCell(int c, int r, const UnicodeString &s)
{
	FCells[std::make_pair(c, r)] = s;
	if (!FHandle)
		return;
	TRect rc = CellRect(c, r);
	InvalidateRect(FHandle, rc.rc(), FALSE);
	if (FEditor && IsWindowVisible(FEditor) && c == FCol && r == FRow && !FSettingEditor)
	{
		FSettingEditor = true;
		SetWindowTextW(FEditor, s.c_str());
		FSettingEditor = false;
	}
}

int TStringGrid::GetColWidth(int c)
{
	auto it = FColWidths.find(c);
	return it == FColWidths.end() ? DefaultColWidth : it->second;
}

void TStringGrid::SetColWidth(int c, int w)
{
	FColWidths[c] = w;
	if (FHandle)
		InvalidateRect(FHandle, NULL, FALSE);
}

int TStringGrid::GetRowHeight(int r)
{
	auto it = FRowHeights.find(r);
	return it == FRowHeights.end() ? DefaultRowHeight : it->second;
}

void TStringGrid::SetRowHeight(int r, int h)
{
	FRowHeights[r] = h;
	if (FHandle)
	{
		InvalidateRect(FHandle, NULL, FALSE);
		UpdateScroll();
	}
}

// Cell bounds in client coordinates; rows scrolled out of view get an empty rectangle.
TRect TStringGrid::CellRect(int c, int r)
{
	int x = 0;
	for (int i = 0; i < c; i++)
		x += GetColWidth(i) + 1;
	int y = 0;
	if (r < FixedRows)
		for (int i = 0; i < r; i++)
			y += GetRowHeight(i) + 1;
	else if (r < FTopRow)
		return TRect();
	else
	{
		for (int i = 0; i < FixedRows; i++)
			y += GetRowHeight(i) + 1;
		for (int i = FTopRow; i < r; i++)
			y += GetRowHeight(i) + 1;
	}
	return TRect(x, y, x + GetColWidth(c), y + GetRowHeight(r));
}

int TStringGrid::VisibleRows()
{
	RECT cr;
	GetClientRect(FHandle, &cr);
	int y = 0;
	for (int i = 0; i < FixedRows; i++)
		y += GetRowHeight(i) + 1;
	int n = 0;
	for (int r = FTopRow; r < RowCount; r++)
	{
		if (y + GetRowHeight(r) > cr.bottom)
			break;
		y += GetRowHeight(r) + 1;
		n++;
	}
	return n < 1 ? 1 : n;
}

int TStringGrid::MaxTopRow()
{
	RECT cr;
	GetClientRect(FHandle, &cr);
	int avail = cr.bottom;
	for (int i = 0; i < FixedRows; i++)
		avail -= GetRowHeight(i) + 1;
	int r = RowCount - 1, used = 0;
	while (r >= FixedRows)
	{
		used += GetRowHeight(r) + 1;
		if (used - 1 > avail)
			break;
		r--;
	}
	return std::max(FixedRows, r + 1);
}

void TStringGrid::UpdateScroll()
{
	if (!FHandle)
		return;
	int maxTop = MaxTopRow();
	if (FTopRow > maxTop)
		FTopRow = maxTop;
	if (FTopRow < FixedRows)
		FTopRow = FixedRows;
	if (ScrollBars != ssVertical && ScrollBars != ssBoth)
		return;
	SCROLLINFO si = {sizeof si, SIF_RANGE | SIF_PAGE | SIF_POS};
	si.nMin = FixedRows;
	si.nMax = RowCount - 1;
	si.nPage = RowCount - maxTop;
	si.nPos = FTopRow;
	SetScrollInfo(FHandle, SB_VERT, &si, TRUE);
}

void TStringGrid::SetTopRow(int top)
{
	int maxTop = MaxTopRow();
	if (top > maxTop)
		top = maxTop;
	if (top < FixedRows)
		top = FixedRows;
	if (top == FTopRow)
		return;
	FTopRow = top;
	InvalidateRect(FHandle, NULL, FALSE);
	UpdateScroll();
	PlaceEditor();
}

// Keeps a shown editor over the selected cell, or hides it while that cell is scrolled away.
void TStringGrid::PlaceEditor()
{
	if (!FEditor || !(Options & goEditing))
		return;
	TRect r = CellRect(FCol, FRow);
	if (r.Height() <= 0)
	{
		ShowWindow(FEditor, SW_HIDE);
		return;
	}
	MoveWindow(FEditor, r.Left, r.Top, r.Width(), r.Height(), TRUE);
	RECT m = {2, 2, r.Width() - 2, r.Height()};
	SendMessageW(FEditor, EM_SETRECTNP, 0, (LPARAM)&m);
}

void TStringGrid::Select(int c, int r)
{
	c = std::max(FixedCols, std::min(c, ColCount - 1));
	r = std::max(FixedRows, std::min(r, RowCount - 1));
	bool focused = GetFocus() == FHandle || (FEditor && GetFocus() == FEditor);
	if (FEditor && IsWindowVisible(FEditor))
	{
		ShowWindow(FEditor, SW_HIDE);
		if (focused)
			::SetFocus(FHandle);
	}
	TRect old = CellRect(FCol, FRow);
	InvalidateRect(FHandle, old.rc(), FALSE);
	FCol = c;
	FRow = r;
	if (r < FTopRow)
		SetTopRow(r);
	else
	{
		int top = FTopRow;
		while (top < MaxTopRow() && CellRect(c, r).Bottom > 0)
		{
			RECT cr;
			GetClientRect(FHandle, &cr);
			if (CellRect(c, r).Bottom <= cr.bottom)
				break;
			SetTopRow(++top);
		}
	}
	TRect now = CellRect(FCol, FRow);
	InvalidateRect(FHandle, now.rc(), FALSE);
	if ((Options & goEditing) && (Options & goAlwaysShowEditor))
		ShowEditor(true);
}

void TStringGrid::ShowEditor(bool selectAll)
{
	if (!FHandle || !(Options & goEditing) || FCol < FixedCols || FRow < FixedRows)
		return;
	bool focused = GetFocus() == FHandle || (FEditor && GetFocus() == FEditor);
	if (!FEditor)
	{
		// Multi-line so that EM_SETRECTNP can give it the cell's text margins, as the VCL's TInplaceEdit does.
		FEditor = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | ES_MULTILINE | ES_AUTOHSCROLL, 0, 0, 0, 0, FHandle,
			(HMENU)1, Inst(), NULL);
		SendMessageW(FEditor, WM_SETFONT, (WPARAM)EffFont()->Handle(), FALSE);
		SetWindowLongPtrW(FEditor, GWLP_USERDATA, (LONG_PTR)this);
		FEditorOld = (WNDPROC)SetWindowLongPtrW(FEditor, GWLP_WNDPROC, (LONG_PTR)EditorProc);
	}
	FEditOrig = GetCell(FCol, FRow);
	FSettingEditor = true;
	SetWindowTextW(FEditor, FEditOrig.c_str());
	FSettingEditor = false;
	PlaceEditor();
	if (CellRect(FCol, FRow).Height() <= 0)
		return;
	ShowWindow(FEditor, SW_SHOW);
	if (focused)
		::SetFocus(FEditor);
	int len = GetWindowTextLengthW(FEditor);
	SendMessageW(FEditor, EM_SETSEL, selectAll ? 0 : len, len);
}

void TStringGrid::HideEditor()
{
	if (!FEditor || !IsWindowVisible(FEditor))
		return;
	bool hadFocus = GetFocus() == FEditor;
	ShowWindow(FEditor, SW_HIDE);
	if (hadFocus)
		::SetFocus(FHandle);
	TRect r = CellRect(FCol, FRow);
	InvalidateRect(FHandle, r.rc(), FALSE);
}

void TStringGrid::KeyDown(WORD key)
{
	int c = FCol, r = FRow;
	switch (key)
	{
	case VK_UP: r--; break;
	case VK_DOWN: r++; break;
	case VK_LEFT: c--; break;
	case VK_RIGHT: c++; break;
	case VK_PRIOR: r -= VisibleRows(); break;
	case VK_NEXT: r += VisibleRows(); break;
	case VK_HOME:
		c = FixedCols;
		if (GetKeyState(VK_CONTROL) < 0)
			r = FixedRows;
		break;
	case VK_END:
		c = ColCount - 1;
		if (GetKeyState(VK_CONTROL) < 0)
			r = RowCount - 1;
		break;
	case VK_F2: ShowEditor(false); return;
	default: return;
	}
	Select(c, r);
}

LRESULT CALLBACK TStringGrid::EditorProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	TStringGrid *g = (TStringGrid *)GetWindowLongPtrW(h, GWLP_USERDATA);
	switch (msg)
	{
	case WM_KEYDOWN:
		if (wp == VK_UP || wp == VK_DOWN || wp == VK_PRIOR || wp == VK_NEXT)
		{
			g->KeyDown((WORD)wp);
			return 0;
		}
		break;
	case WM_CHAR:
		if (wp == L'\r')
		{
			if (g->Options & goAlwaysShowEditor)
				SendMessageW(h, EM_SETSEL, 0, -1);
			else
				g->HideEditor();
			return 0;
		}
		if (wp == 27)
		{
			g->FCells[std::make_pair(g->FCol, g->FRow)] = g->FEditOrig;
			g->FSettingEditor = true;
			SetWindowTextW(h, g->FEditOrig.c_str());
			g->FSettingEditor = false;
			if (g->Options & goAlwaysShowEditor)
				SendMessageW(h, EM_SETSEL, 0, -1);
			else
				g->HideEditor();
			return 0;
		}
		if (wp == L'\t' || wp == L'\n')
			return 0;
		break;
	case WM_KILLFOCUS:
		if ((HWND)wp != g->FHandle)
		{
			InvalidateRect(g->FHandle, NULL, FALSE);
			if (!(g->Options & goAlwaysShowEditor))
				ShowWindow(h, SW_HIDE);
		}
		break;
	case WM_CONTEXTMENU:
		if (g->PopupMenu)
		{
			PopupAt(g, g->PopupMenu, lp);
			return 0;
		}
		break;
	}
	return CallWindowProcW(g->FEditorOld, h, msg, wp, lp);
}

void TStringGrid::Paint(HDC dc)
{
	RECT cr;
	GetClientRect(FHandle, &cr);
	HDC mem = CreateCompatibleDC(dc);
	HBITMAP bmp = CreateCompatibleBitmap(dc, std::max<LONG>(cr.right, 1), std::max<LONG>(cr.bottom, 1));
	HGDIOBJ oldBmp = SelectObject(mem, bmp);
	::FillRect(mem, &cr, BrushFor(EffColor()));
	HGDIOBJ oldFont = SelectObject(mem, EffFont()->Handle());
	SetBkMode(mem, TRANSPARENT);
	HPEN fixedPen = CreatePen(PS_SOLID, 1, ColorToRGB(clBlack));
	HPEN cellPen = CreatePen(PS_SOLID, 1, ColorToRGB(clSilver));
	HGDIOBJ oldPen = SelectObject(mem, cellPen);
	bool focused = GetFocus() == FHandle || (FEditor && GetFocus() == FEditor);
	TFont *font = EffFont();
	Canvas->Handle = mem;

	std::vector<int> rows;
	for (int r = 0; r < FixedRows && r < RowCount; r++)
		rows.push_back(r);
	for (int r = FTopRow; r < RowCount; r++)
	{
		if (CellRect(0, r).Top >= cr.bottom)
			break;
		rows.push_back(r);
	}
	for (int r : rows)
		for (int c = 0; c < ColCount; c++)
		{
			TRect rect = CellRect(c, r);
			if (rect.Left >= cr.right)
				break;
			bool fixed = c < FixedCols || r < FixedRows;
			TGridDrawState st = 0;
			if (fixed)
				st |= gdFixed;
			else if (c == FCol && r == FRow)
			{
				st |= gdSelected;
				if (focused)
					st |= gdFocused;
			}
			TColor bg = EffColor(), fg = font->Color;
			if (fixed)
				bg = clBtnFace;
			else if ((st & gdSelected) && (!(st & gdFocused) || (Options & (goDrawFocusSelected | goRowSelect))))
			{
				bg = clHighlight;
				fg = clHighlightText;
			}
			Canvas->Brush->Color = bg;
			::FillRect(mem, rect.rc(), BrushFor(bg));
			SetTextColor(mem, ColorToRGB(fg));
			UnicodeString s = GetCell(c, r);
			ExtTextOutW(mem, rect.Left + 2, rect.Top + 2, ETO_CLIPPED, rect.rc(), s.c_str(), s.Length(), NULL);
			if (OnDrawCell)
			{
				TRect arg = rect;
				Fire(OnDrawCell, (TObject *)this, c, r, arg, st);
			}
			if (fixed)
			{
				RECT e = *rect.rc();
				DrawEdge(mem, &e, BDR_RAISEDINNER, BF_RECT);
			}
			else if ((st & gdFocused) && (Options & (goEditing | goAlwaysShowEditor)) != (goEditing | goAlwaysShowEditor) &&
				!(Options & goRowSelect))
				DrawFocusRect(mem, rect.rc());
			// Grid lines to the right of and below the cell: black in the fixed area, silver elsewhere.
			SelectObject(mem, fixed ? fixedPen : cellPen);
			bool vert = fixed ? (Options & goFixedVertLine) != 0 : (Options & goVertLine) != 0;
			bool horz = fixed ? (Options & goFixedHorzLine) != 0 : (Options & goHorzLine) != 0;
			if (vert)
			{
				MoveToEx(mem, rect.Right, rect.Top, NULL);
				LineTo(mem, rect.Right, rect.Bottom + 1);
			}
			if (horz)
			{
				MoveToEx(mem, rect.Left, rect.Bottom, NULL);
				LineTo(mem, rect.Right + 1, rect.Bottom);
			}
		}
	Canvas->Handle = NULL;
	BitBlt(dc, 0, 0, cr.right, cr.bottom, mem, 0, 0, SRCCOPY);
	SelectObject(mem, oldPen);
	SelectObject(mem, oldFont);
	SelectObject(mem, oldBmp);
	DeleteObject(fixedPen);
	DeleteObject(cellPen);
	DeleteObject(bmp);
	DeleteDC(mem);
}

LRESULT TStringGrid::WndProc(UINT msg, WPARAM wp, LPARAM lp)
{
	switch (msg)
	{
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC dc = BeginPaint(FHandle, &ps);
		Paint(dc);
		EndPaint(FHandle, &ps);
		return 0;
	}
	case WM_ERASEBKGND:
		return 1;
	case WM_SIZE:
		UpdateScroll();
		PlaceEditor();
		break;
	case WM_COMMAND:
		if (FEditor && (HWND)lp == FEditor)
		{
			if (HIWORD(wp) == EN_CHANGE && !FSettingEditor)
			{
				int n = GetWindowTextLengthW(FEditor);
				std::wstring s(n + 1, L'\0');
				n = GetWindowTextW(FEditor, &s[0], n + 1);
				s.resize(n);
				FCells[std::make_pair(FCol, FRow)] = s;
				Fire(OnSetEditText, (TObject *)this, FCol, FRow, UnicodeString(s));
			}
			return 0;
		}
		break;
	case WM_VSCROLL:
	{
		int top = FTopRow;
		switch (LOWORD(wp))
		{
		case SB_LINEUP: top--; break;
		case SB_LINEDOWN: top++; break;
		case SB_PAGEUP: top -= VisibleRows(); break;
		case SB_PAGEDOWN: top += VisibleRows(); break;
		case SB_THUMBTRACK:
		case SB_THUMBPOSITION:
		{
			SCROLLINFO si = {sizeof si, SIF_TRACKPOS};
			GetScrollInfo(FHandle, SB_VERT, &si);
			top = si.nTrackPos;
			break;
		}
		case SB_TOP: top = FixedRows; break;
		case SB_BOTTOM: top = RowCount; break;
		}
		SetTopRow(top);
		return 0;
	}
	case WM_MOUSEWHEEL:
		KeyDown((short)HIWORD(wp) > 0 ? VK_UP : VK_DOWN);
		return 0;
	case WM_LBUTTONDOWN:
	case WM_LBUTTONDBLCLK:
	{
		bool hadFocus = GetFocus() == FHandle || (FEditor && GetFocus() == FEditor);
		if (!hadFocus)
			::SetFocus(FHandle);
		int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
		RECT cr;
		GetClientRect(FHandle, &cr);
		for (int r = FTopRow; r < RowCount; r++)
		{
			TRect rr = CellRect(0, r);
			if (rr.Top >= cr.bottom)
				break;
			if (y < rr.Top || y > rr.Bottom)
				continue;
			for (int c = FixedCols; c < ColCount; c++)
			{
				TRect rc = CellRect(c, r);
				if (x >= rc.Left && x <= rc.Right)
				{
					if (c == FCol && r == FRow)
					{
						if (hadFocus && (Options & goEditing))
							ShowEditor(false);
					}
					else
						Select(c, r);
					return 0;
				}
			}
		}
		return 0;
	}
	case WM_KEYDOWN:
		KeyDown((WORD)wp);
		return 0;
	case WM_CHAR:
		if (wp >= L' ' && wp != 127 && (Options & goEditing))
		{
			ShowEditor(true);
			if (FEditor && IsWindowVisible(FEditor))
				SendMessageW(FEditor, WM_CHAR, wp, lp);
		}
		else if (wp == L'\r' && (Options & goEditing))
			ShowEditor(true);
		return 0;
	case WM_SETFOCUS:
		InvalidateRect(FHandle, NULL, FALSE);
		if ((Options & goEditing) && (Options & goAlwaysShowEditor))
			ShowEditor(true);
		return 0;
	case WM_KILLFOCUS:
		InvalidateRect(FHandle, NULL, FALSE);
		if ((HWND)wp != FEditor && !(Options & goAlwaysShowEditor))
			HideEditor();
		return 0;
	}
	return TWinControl::WndProc(msg, wp, lp);
}

//---------------------------------------------------------------------------
// Menus
namespace
{
std::vector<TMenuItem *> &AllMenuItems()
{
	static std::vector<TMenuItem *> v;
	return v;
}
} // namespace

TMenuItem::TMenuItem(TComponent *owner) : TComponent(owner), FId(100 + (UINT)AllMenuItems().size())
{
	AllMenuItems().push_back(this);
}

void TMenuItem::SetParentComponent(TComponent *parent)
{
	if (TMainMenu *m = dynamic_cast<TMainMenu *>(parent))
		m->Items.push_back(this);
	else if (TPopupMenu *p = dynamic_cast<TPopupMenu *>(parent))
		p->Items.push_back(this);
	else if (TMenuItem *i = dynamic_cast<TMenuItem *>(parent))
		i->Items.push_back(this);
}

void TMenuItem::SetCaption(const UnicodeString &s)
{
	FCaption = s;
	if (FMenu)
	{
		ModifyMenuW(FMenu, FId, MF_BYCOMMAND | MF_STRING, FId, s.c_str());
		if (FOwnerWnd)
			DrawMenuBar(FOwnerWnd);
	}
}

void TMenuItem::Click() { Fire(OnClick, (TObject *)this); }

TMenuItem *TMenuItem::FindById(UINT id)
{
	for (TMenuItem *m : AllMenuItems())
		if (m->FId == id)
			return m;
	return nullptr;
}

void AppendMenuItems(HMENU menu, std::vector<TMenuItem *> &items, HWND owner)
{
	for (TMenuItem *m : items)
	{
		if (m->FCaption == L"-")
			AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
		else if (m->Items.empty())
			AppendMenuW(menu, MF_STRING, m->FId, m->FCaption.c_str());
		else
		{
			HMENU sub = CreatePopupMenu();
			AppendMenuItems(sub, m->Items, owner);
			AppendMenuW(menu, MF_STRING | MF_POPUP, (UINT_PTR)sub, m->FCaption.c_str());
		}
		m->FMenu = menu;
		m->FOwnerWnd = owner;
	}
}

HMENU TMainMenu::Build(HWND owner)
{
	HMENU menu = CreateMenu();
	AppendMenuItems(menu, Items, owner);
	return menu;
}

void TPopupMenu::Popup(HWND owner, int x, int y)
{
	HMENU menu = CreatePopupMenu();
	AppendMenuItems(menu, Items, NULL);
	UINT cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, x, y, 0, owner, NULL);
	for (TMenuItem *m : Items)
		m->FMenu = NULL;
	DestroyMenu(menu);
	if (cmd)
		if (TMenuItem *m = TMenuItem::FindById(cmd))
			m->Click();
}

//---------------------------------------------------------------------------
// TSaveDialog
bool TSaveDialog::Execute()
{
	std::vector<wchar_t> file(MAX_PATH * 4, L'\0');
	wcsncpy_s(file.data(), file.size(), FileName.c_str(), _TRUNCATE);
	std::wstring filter = Filter.str();
	for (wchar_t &ch : filter)
		if (ch == L'|')
			ch = L'\0';
	filter.push_back(L'\0');
	filter.push_back(L'\0');
	OPENFILENAMEW ofn = {sizeof ofn};
	ofn.hwndOwner = Application->OwnerWindow();
	ofn.lpstrFilter = Filter.IsEmpty() ? NULL : filter.c_str();
	ofn.nFilterIndex = 1;
	ofn.lpstrFile = file.data();
	ofn.nMaxFile = (DWORD)file.size();
	ofn.lpstrInitialDir = InitialDir.IsEmpty() ? NULL : InitialDir.c_str();
	ofn.lpstrTitle = Title.IsEmpty() ? NULL : Title.c_str();
	ofn.lpstrDefExt = DefaultExt.IsEmpty() ? NULL : DefaultExt.c_str();
	ofn.Flags = OFN_EXPLORER | OFN_HIDEREADONLY | OFN_ENABLESIZING;
	if (!GetSaveFileNameW(&ofn))
		return false;
	FileName = file.data();
	return true;
}

//---------------------------------------------------------------------------
// TForm
void TForm::CreateWnd()
{
	DWORD style, ex = 0;
	switch (BorderStyle)
	{
	case bsNone: style = WS_POPUP; break;
	case bsSingle:
	case bsToolWindow: style = WS_CAPTION; break;
	case bsDialog: style = WS_CAPTION; ex = WS_EX_DLGMODALFRAME; break;
	default: style = WS_CAPTION | WS_THICKFRAME; break;
	}
	if (BorderStyle != bsNone && (BorderIcons & biSystemMenu))
	{
		style |= WS_SYSMENU;
		if (BorderStyle != bsDialog && BorderStyle != bsToolWindow && BorderStyle != bsSizeToolWin)
		{
			if (BorderIcons & biMinimize)
				style |= WS_MINIMIZEBOX;
			if (BorderIcons & biMaximize)
				style |= WS_MAXIMIZEBOX;
		}
	}
	style |= WS_CLIPCHILDREN;
	if (ClientWidth > 0 && ClientHeight > 0)
	{
		RECT r = {0, 0, ClientWidth, ClientHeight};
		AdjustWindowRectEx(&r, style, FMenu != nullptr, ex);
		Width = r.right - r.left;
		Height = r.bottom - r.top;
	}
	if (Position == poDesktopCenter || Position == poScreenCenter)
	{
		Left = (GetSystemMetrics(SM_CXSCREEN) - Width) / 2;
		Top = (GetSystemMetrics(SM_CYSCREEN) - Height) / 2;
	}
	HWND h = CreateWindowExW(ex, FormClass, FCaption.c_str(), style, Left, Top, Width, Height, NULL, NULL, Inst(),
		static_cast<TWinControl *>(this));
	if (!h)
		return;
	FHandle = h;
	SetPropW(h, PropName, (HANDLE)this);
	if (FMenu)
		::SetMenu(h, FMenu->Build(h));
}

void TForm::SetMenu(TMainMenu *m)
{
	FMenu = m;
	if (FHandle)
	{
		HMENU old = GetMenu() ? ::GetMenu(FHandle) : NULL;
		::SetMenu(FHandle, m ? m->Build(FHandle) : NULL);
		if (old)
			DestroyMenu(old);
	}
}

void TForm::Show()
{
	if (!FHandle)
		CreateHandle();
	Fire(OnShow, (TObject *)this);
	Visible = true;
	ShowWindow(FHandle, SW_SHOW);
	UpdateWindow(FHandle);
}

void TForm::DoCreate() { Fire(OnCreate, (TObject *)this); }

void TForm::TabNext(HWND from, bool back)
{
	std::vector<TControl *> list;
	TabList(list);
	if (list.empty())
		return;
	int n = (int)list.size(), cur = -1;
	for (int i = 0; i < n; i++)
		if (list[i]->FHandle == from || IsChild(list[i]->FHandle, from))
			cur = i;
	int next = cur < 0 ? (back ? n - 1 : 0) : (cur + (back ? n - 1 : 1)) % n;
	TControl *c = list[next];
	c->SetFocus();
	// Like the VCL's AutoSelect, an edit entered with Tab has its text selected.
	if (dynamic_cast<TEdit *>(c) && !dynamic_cast<TMemo *>(c))
		SendMessageW(c->FHandle, EM_SETSEL, 0, -1);
}

LRESULT TForm::WndProc(UINT msg, WPARAM wp, LPARAM lp)
{
	switch (msg)
	{
	case WM_CLOSE:
	{
		TCloseAction action = caHide;
		Fire(OnClose, (TObject *)this, action);
		if (action == caNone)
			return 0;
		// As in the VCL, closing the main form ends the application; other forms are hidden.
		if (this == Application->MainForm)
			Application->Terminate();
		else
			ShowWindow(FHandle, SW_HIDE);
		return 0;
	}
	case WM_ACTIVATE:
		if (LOWORD(wp) == WA_INACTIVE)
		{
			HWND f = GetFocus();
			if (f && IsChild(FHandle, f))
				FLastFocus = f;
		}
		else if (FLastFocus && IsWindow(FLastFocus) && IsChild(FHandle, FLastFocus) && IsWindowVisible(FLastFocus))
		{
			::SetFocus(FLastFocus);
			return 0;
		}
		break;
	}
	return TWinControl::WndProc(msg, wp, lp);
}

//---------------------------------------------------------------------------
// Streams
int TStream::GetSize()
{
	int pos = Seek(0, soFromCurrent);
	int size = Seek(0, soFromEnd);
	Seek(pos, soFromBeginning);
	return size;
}

void TStream::ReadBuffer(void *buffer, int count)
{
	if (count != 0 && Read(buffer, count) != count)
		throw EReadError(L"Stream read error");
}

void TStream::WriteBuffer(const void *buffer, int count)
{
	if (count != 0 && Write(buffer, count) != count)
		throw EWriteError(L"Stream write error");
}

void TMemoryStream::SetCapacity(int c)
{
	if (c <= FCapacity)
		return;
	int n = std::max(c, FCapacity + FCapacity / 4);
	char *p = (char *)realloc(FData, n);
	if (!p)
		throw Exception(L"Out of memory");
	FData = p;
	FCapacity = n;
}

int TMemoryStream::Read(void *buffer, int count)
{
	if (count <= 0 || FPosition >= FSize)
		return 0;
	int n = std::min(count, FSize - FPosition);
	memcpy(buffer, FData + FPosition, n);
	FPosition += n;
	return n;
}

int TMemoryStream::Write(const void *buffer, int count)
{
	if (count <= 0 || FPosition < 0)
		return 0;
	int end = FPosition + count;
	if (end > FSize)
	{
		SetCapacity(end);
		FSize = end;
	}
	memcpy(FData + FPosition, buffer, count);
	FPosition = end;
	return count;
}

int TMemoryStream::Seek(int offset, int origin)
{
	switch (origin)
	{
	case soFromBeginning: FPosition = offset; break;
	case soFromCurrent: FPosition += offset; break;
	case soFromEnd: FPosition = FSize + offset; break;
	}
	return FPosition;
}

void TMemoryStream::SetSize(int size)
{
	SetCapacity(size);
	FSize = size;
	if (FPosition > size)
		FPosition = size;
}

void TMemoryStream::LoadFromFile(const UnicodeString &name)
{
	TFileStream fs(name, fmOpenRead);
	int size = fs.Size;
	SetSize(size);
	FPosition = 0;
	if (size)
		fs.ReadBuffer(FData, size);
}

void TMemoryStream::SaveToFile(const UnicodeString &name)
{
	TFileStream fs(name, fmCreate);
	if (FSize)
		fs.WriteBuffer(FData, FSize);
}

int THandleStream::Read(void *buffer, int count)
{
	DWORD n = 0;
	return ReadFile(FHandle, buffer, count, &n, NULL) ? (int)n : -1;
}

int THandleStream::Write(const void *buffer, int count)
{
	DWORD n = 0;
	return WriteFile(FHandle, buffer, count, &n, NULL) ? (int)n : -1;
}

int THandleStream::Seek(int offset, int origin)
{
	DWORD method = origin == soFromCurrent ? FILE_CURRENT : origin == soFromEnd ? FILE_END : FILE_BEGIN;
	return (int)SetFilePointer(FHandle, offset, NULL, method);
}

void THandleStream::SetSize(int size)
{
	Seek(size, soFromBeginning);
	SetEndOfFile(FHandle);
}

TFileStream::TFileStream(const UnicodeString &name, unsigned short mode)
{
	if (mode == fmCreate)
	{
		FHandle = CreateFileW(name.c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
			FILE_ATTRIBUTE_NORMAL, NULL);
		if (FHandle == INVALID_HANDLE_VALUE)
			throw EFCreateError(L"Cannot create file \"" + FullPath(name) + L"\". " + SysErrorMessage(GetLastError()));
		return;
	}
	static const DWORD access[] = {GENERIC_READ, GENERIC_WRITE, GENERIC_READ | GENERIC_WRITE, GENERIC_READ};
	static const DWORD share[] = {FILE_SHARE_READ | FILE_SHARE_WRITE, 0, FILE_SHARE_READ, FILE_SHARE_WRITE,
		FILE_SHARE_READ | FILE_SHARE_WRITE};
	int s = (mode >> 4) & 0xF;
	FHandle = CreateFileW(name.c_str(), access[mode & 3], share[s <= 4 ? s : 0], NULL, OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL, NULL);
	if (FHandle == INVALID_HANDLE_VALUE)
		throw EFOpenError(L"Cannot open file \"" + FullPath(name) + L"\". " + SysErrorMessage(GetLastError()));
}

TFileStream::~TFileStream()
{
	if (FHandle != INVALID_HANDLE_VALUE)
		CloseHandle(FHandle);
}

//---------------------------------------------------------------------------
// TApplication
void TApplication::Initialize()
{
	// GDI+ draws the glow buttons. It is left for the system to shut down at exit.
	Gdiplus::GdiplusStartupInput gsi;
	ULONG_PTR gdiplusToken;
	Gdiplus::GdiplusStartup(&gdiplusToken, &gsi, NULL);

	WNDCLASSEXW wc = {sizeof wc};
	wc.lpfnWndProc = ContainerProc;
	wc.hInstance = Inst();
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.style = CS_DBLCLKS;
	wc.lpszClassName = BoxClass;
	RegisterClassExW(&wc);
	wc.lpszClassName = GridClass;
	RegisterClassExW(&wc);
	wc.hIcon = LoadIconW(Inst(), L"MAINICON");
	wc.hIconSm = (HICON)LoadImageW(Inst(), L"MAINICON", IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
		GetSystemMetrics(SM_CYSMICON), 0);
	wc.lpszClassName = FormClass;
	RegisterClassExW(&wc);

	// The VCL's default title is the exe's name without its extension.
	wchar_t path[MAX_PATH];
	GetModuleFileNameW(NULL, path, MAX_PATH);
	std::wstring t = path;
	size_t slash = t.find_last_of(L"\\/");
	if (slash != std::wstring::npos)
		t = t.substr(slash + 1);
	size_t dot = t.find_last_of(L'.');
	if (dot != std::wstring::npos)
		t = t.substr(0, dot);
	Title = t;
}

bool TApplication::Dispatch(MSG &msg)
{
	if (msg.message == WM_KEYDOWN)
	{
		HWND root = GetAncestor(msg.hwnd, GA_ROOT);
		TForm *form = IsOurClass(root) ? dynamic_cast<TForm *>((TWinControl *)GetWindowLongPtrW(root, GWLP_USERDATA))
									   : nullptr;
		if (form)
		{
			if (msg.wParam == VK_TAB && GetKeyState(VK_CONTROL) >= 0)
			{
				form->TabNext(msg.hwnd, GetKeyState(VK_SHIFT) < 0);
				return true;
			}
			if (msg.wParam == VK_RETURN && dynamic_cast<TButton *>(ControlOf(msg.hwnd)))
			{
				SendMessageW(msg.hwnd, BM_CLICK, 0, 0);
				return true;
			}
		}
	}
	TranslateMessage(&msg);
	DispatchMessageW(&msg);
	return true;
}

void TApplication::Run()
{
	TForm *f = FMainForm;
	if (!f)
		return;
	f->Show();
	std::vector<TControl *> tabs;
	f->TabList(tabs);
	if (!tabs.empty())
		tabs[0]->SetFocus();
	MSG msg;
	while (!FTerminated)
	{
		int r = GetMessageW(&msg, NULL, 0, 0);
		if (r <= 0)
			break;
		Dispatch(msg);
	}
	FTerminated = true;
	if (f->FHandle)
		DestroyWindow(f->FHandle);
}

void TApplication::ProcessMessages()
{
	MSG msg;
	while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
	{
		if (msg.message == WM_QUIT)
		{
			FTerminated = true;
			break;
		}
		Dispatch(msg);
	}
}

void TApplication::ShowException(Exception *e)
{
	UnicodeString m = e->Message;
	if (!m.IsEmpty() && m[m.Length()] > L'.')
		m += L".";
	MessageBoxW(OwnerWindow(), m.c_str(), Title.c_str(), MB_OK | MB_ICONSTOP);
}

HWND TApplication::OwnerWindow()
{
	HWND a = GetActiveWindow();
	if (a)
		return a;
	return FMainForm ? FMainForm->FHandle : NULL;
}
