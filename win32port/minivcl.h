//---------------------------------------------------------------------------
// minivcl.h: a small stand-in for the parts of the VCL that XCE Tools 2 uses, written on plain Win32, so the
// unchanged C++Builder units build with clang-cl (or MSVC) for a 32-bit Windows exe. It is not the VCL: only
// the classes, properties and events the six forms use are here, with the same names and types.
//
// The forms' .dfm files are turned into C++ by tools/dfm2cpp.py (win32port/gen/<Unit>_dfm.cpp). Each one defines
// NewForm<TForm>(), which builds the form's components from the .dfm properties, creates the windows and fires
// OnCreate.
//---------------------------------------------------------------------------
#ifndef MiniVclH
#define MiniVclH

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

// C++Builder keywords and macros. __fastcall is the VCL's register convention, which the port does not need:
// every caller is compiled from source, and clang rejects it on constructors. It is defined away only after the
// system headers above, so their declarations keep their calling conventions.
#define __fastcall
#define __published public
#define PACKAGE
#define __classid(T) ((T *)0)

class TComponent;
class TForm;
// Each generated .dfm loader defines NewForm<TFormClass>().
template <class T> TForm *NewForm(TComponent *Owner, T **Ref);
#define USEFORM(FileName, FormName)                                                                             \
	class T##FormName;                                                                                          \
	extern T##FormName *FormName;                                                                               \
	template <> TForm *NewForm<T##FormName>(TComponent * Owner, T##FormName * *Ref)

//---------------------------------------------------------------------------
// Strings
class UnicodeString
{
	std::wstring s;

public:
	UnicodeString() {}
	UnicodeString(const wchar_t *p) : s(p ? p : L"") {}
	UnicodeString(const char *p);
	UnicodeString(const std::wstring &w) : s(w) {}
	UnicodeString(wchar_t c) : s(1, c) {}

	const wchar_t *c_str() const { return s.c_str(); }
	const std::wstring &str() const { return s; }
	int Length() const { return (int)s.size(); }
	bool IsEmpty() const { return s.empty(); }
	// 1-based, like the VCL.
	UnicodeString SubString(int index, int count) const;
	wchar_t operator[](int index) const { return s[index - 1]; }
	UnicodeString &sprintf(const wchar_t *format, ...);
	int ToInt() const;
	double ToDouble() const;

	UnicodeString &operator+=(const UnicodeString &o) { s += o.s; return *this; }
	friend UnicodeString operator+(const UnicodeString &a, const UnicodeString &b) { return UnicodeString(a.s + b.s); }
	friend UnicodeString operator+(const wchar_t *a, const UnicodeString &b) { return UnicodeString(std::wstring(a) + b.s); }
	friend UnicodeString operator+(const UnicodeString &a, const wchar_t *b) { return UnicodeString(a.s + b); }
	friend bool operator==(const UnicodeString &a, const UnicodeString &b) { return a.s == b.s; }
	friend bool operator!=(const UnicodeString &a, const UnicodeString &b) { return a.s != b.s; }
	friend bool operator==(const UnicodeString &a, const wchar_t *b) { return a.s == b; }
	friend bool operator!=(const UnicodeString &a, const wchar_t *b) { return a.s != b; }
	friend bool operator<(const UnicodeString &a, const UnicodeString &b) { return a.s < b.s; }
};
typedef UnicodeString String;

UnicodeString StripHotkey(const UnicodeString &s);
UnicodeString GetCurrentDir();
bool SetCurrentDir(const UnicodeString &dir);
bool FileExists(const UnicodeString &name);
inline BOOL DeleteFileW(const UnicodeString &name) { return ::DeleteFileW(name.c_str()); }
void ShowMessage(const UnicodeString &msg);

//---------------------------------------------------------------------------
// Exceptions
class Exception
{
public:
	UnicodeString Message;
	Exception(const UnicodeString &msg) : Message(msg) {}
	virtual ~Exception() {}
};
class EConvertError : public Exception { public: EConvertError(const UnicodeString &m) : Exception(m) {} };
class EFOpenError : public Exception { public: EFOpenError(const UnicodeString &m) : Exception(m) {} };
class EFCreateError : public Exception { public: EFCreateError(const UnicodeString &m) : Exception(m) {} };
class EReadError : public Exception { public: EReadError(const UnicodeString &m) : Exception(m) {} };
class EWriteError : public Exception { public: EWriteError(const UnicodeString &m) : Exception(m) {} };

//---------------------------------------------------------------------------
// Basic types
typedef unsigned int TColor;
const TColor clSystemColor = 0xFF000000;
const TColor clBtnFace = clSystemColor | COLOR_BTNFACE;
const TColor clWindow = clSystemColor | COLOR_WINDOW;
const TColor clWindowText = clSystemColor | COLOR_WINDOWTEXT;
const TColor clHighlight = clSystemColor | COLOR_HIGHLIGHT;
const TColor clHighlightText = clSystemColor | COLOR_HIGHLIGHTTEXT;
const TColor clBtnShadow = clSystemColor | COLOR_BTNSHADOW;
const TColor clBlack = 0x000000, clMaroon = 0x000080, clGreen = 0x008000, clNavy = 0x800000;
const TColor clPurple = 0x800080, clSilver = 0xC0C0C0, clRed = 0x0000FF, clWhite = 0xFFFFFF;
const TColor clGray = 0x808080, clBlue = 0xFF0000, clLime = 0x00FF00;
COLORREF ColorToRGB(TColor c);

typedef int TCursor;
const TCursor crDefault = 0, crHandPoint = -21;

enum TAlignment { taLeftJustify, taRightJustify, taCenter };
enum TEditCharCase { ecNormal, ecUpperCase, ecLowerCase };
enum TScrollStyle { ssNone, ssHorizontal, ssVertical, ssBoth };
enum TCheckBoxState { cbUnchecked, cbChecked, cbGrayed };
enum TComboBoxStyle { csDropDown, csSimple, csDropDownList };
enum TPosition { poDesigned, poDefault, poDefaultPosOnly, poDefaultSizeOnly, poScreenCenter, poDesktopCenter };
enum TFormBorderStyle { bsNone, bsSingle, bsSizeable, bsDialog, bsToolWindow, bsSizeToolWin };
enum TCloseAction { caNone, caHide, caFree, caMinimize };

// Sets are bit masks here: [a, b] in a .dfm becomes (a | b).
typedef unsigned int TBorderIcons;
const TBorderIcons biSystemMenu = 1, biMinimize = 2, biMaximize = 4, biHelp = 8;
typedef unsigned int TFontStyles;
const TFontStyles fsBold = 1, fsItalic = 2, fsUnderline = 4, fsStrikeOut = 8;
typedef unsigned int TGridOptions;
const TGridOptions goFixedVertLine = 1, goFixedHorzLine = 2, goVertLine = 4, goHorzLine = 8, goRangeSelect = 16,
	goDrawFocusSelected = 32, goRowSizing = 64, goColSizing = 128, goRowMoving = 256, goColMoving = 512,
	goEditing = 1024, goTabs = 2048, goRowSelect = 4096, goAlwaysShowEditor = 8192, goThumbTracking = 16384;
typedef unsigned int TGridDrawState;
const TGridDrawState gdSelected = 1, gdFocused = 2, gdFixed = 4;
typedef unsigned int TShiftState;
const TShiftState ssShift = 1, ssAlt = 2, ssCtrl = 4;

// Same layout as RECT.
struct TRect
{
	LONG Left, Top, Right, Bottom;
	TRect() : Left(0), Top(0), Right(0), Bottom(0) {}
	TRect(int l, int t, int r, int b) : Left(l), Top(t), Right(r), Bottom(b) {}
	RECT *rc() { return reinterpret_cast<RECT *>(this); }
	const RECT *rc() const { return reinterpret_cast<const RECT *>(this); }
	int Width() const { return Right - Left; }
	int Height() const { return Bottom - Top; }
};

class TObject
{
public:
	virtual ~TObject() {}
};

typedef std::function<void(TObject *)> TNotifyEvent;
typedef std::function<void(TObject *, TCloseAction &)> TCloseEvent;
typedef std::function<void(TObject *, WORD &, TShiftState)> TKeyEvent;
typedef std::function<void(TObject *, int, int, TRect &, TGridDrawState)> TDrawCellEvent;
typedef std::function<void(TObject *, int, int, const UnicodeString)> TSetEditEvent;

class TComponent : public TObject
{
public:
	TComponent *Owner;
	UnicodeString Name;
	explicit TComponent(TComponent *owner) : Owner(owner) {}
	// Called by the generated .dfm loaders for each nested object.
	virtual void SetParentComponent(TComponent *parent) {}
};

//---------------------------------------------------------------------------
// Strings lists
class TStrings : public TObject
{
public:
	virtual int Add(const UnicodeString &s) = 0;
	virtual void Clear() = 0;
	virtual int GetCount() = 0;
	virtual UnicodeString Get(int index) = 0;
	__declspec(property(get = GetCount)) int Count;
};

class TStringList : public TStrings
{
public:
	std::vector<UnicodeString> Items;
	int Add(const UnicodeString &s) override { Items.push_back(s); return (int)Items.size() - 1; }
	void Clear() override { Items.clear(); }
	int GetCount() override { return (int)Items.size(); }
	UnicodeString Get(int index) override { return Items[index]; }
};

//---------------------------------------------------------------------------
// Graphics
class TFont : public TObject
{
	HFONT FHandle = NULL;

public:
	TColor Color = clWindowText;
	int Height = -11;
	UnicodeString Name = L"MS Sans Serif";
	TFontStyles Style = 0;
	int Charset = DEFAULT_CHARSET;
	~TFont() { if (FHandle) DeleteObject(FHandle); }
	HFONT Handle();
};

class TBrush : public TObject
{
public:
	TColor Color = clWhite;
};

class TCanvas : public TObject
{
public:
	HDC Handle = NULL;
	TBrush *Brush = new TBrush;
	~TCanvas() { delete Brush; }
	void FrameRect(const TRect &r);
	void FillRect(const TRect &r);
};

HBRUSH BrushFor(TColor c);

//---------------------------------------------------------------------------
// Controls
class TPopupMenu;
class TWinControl;

class TControl : public TComponent
{
	friend class TWinControl;
	friend LRESULT CALLBACK NativeProc(HWND, UINT, WPARAM, LPARAM);

protected:
	TWinControl *FParent = nullptr;
	UnicodeString FCaption;
	TColor FColor = clBtnFace;
	WNDPROC FOldProc = nullptr;
	bool FLoading = true;
	virtual void CreateWnd() {}
	// Creates a native control (or one of ours, when cls is a mini-VCL class) with this control's bounds.
	HWND MakeWindow(const wchar_t *cls, const wchar_t *text, DWORD style, DWORD exStyle);
	virtual LRESULT NativeMessage(UINT msg, WPARAM wp, LPARAM lp);
	LRESULT CallOld(UINT msg, WPARAM wp, LPARAM lp);

public:
	HWND FHandle = NULL;
	int Left = 0, Top = 0, Width = 0, Height = 0;
	int TabOrder = -1;
	TFont *Font = new TFont;
	bool ParentFont = true;
	bool ParentColor = false;
	TCursor Cursor = crDefault;
	bool ShowHint = false, ParentShowHint = true;
	bool Visible = true;
	bool Enabled = true;
	bool TabStop = true;
	TPopupMenu *PopupMenu = nullptr;
	TNotifyEvent OnClick;

	explicit TControl(TComponent *owner) : TComponent(owner) {}
	~TControl() { delete Font; }

	void SetParentComponent(TComponent *parent) override;
	TWinControl *GetParent() { return FParent; }
	void SetParent(TWinControl *parent);
	__declspec(property(get = GetParent, put = SetParent)) TWinControl *Parent;

	virtual UnicodeString GetCaption();
	virtual void SetCaption(const UnicodeString &s);
	__declspec(property(get = GetCaption, put = SetCaption)) UnicodeString Caption;

	TColor GetColor() { return FColor; }
	void SetColor(TColor c) { FColor = c; ParentColor = false; if (FHandle) InvalidateRect(FHandle, NULL, TRUE); }
	__declspec(property(get = GetColor, put = SetColor)) TColor Color;

	// The color and font in effect, following ParentColor / ParentFont.
	TColor EffColor();
	TFont *EffFont();

	// Creates the window (once the parent has one) and, for containers, the children's windows.
	virtual void CreateHandle();
	// What a WM_CTLCOLOR* message from this control's window answers.
	virtual HBRUSH CtlColor(HDC dc, UINT msg);
	// WM_COMMAND / WM_NOTIFY codes sent by this control's window to its parent.
	virtual void Command(WORD code, WORD id) {}
	// WM_DRAWITEM sent by this control's window (an owner-drawn button) to its parent.
	virtual void DrawItem(DRAWITEMSTRUCT *dis) {}
	virtual bool CanFocus() { return false; }
	// The window that takes the focus for this control.
	virtual HWND FocusWindow() { return FHandle; }
	virtual void Click();

	void BringToFront();
	void Refresh();
	void SetFocus();
	void SetBounds(int l, int t, int w, int h);
	void Loaded();
};

class TWinControl : public TControl
{
	friend class TControl;

protected:
	std::vector<TControl *> FControls;

public:
	explicit TWinControl(TComponent *owner) : TControl(owner) {}
	void CreateHandle() override;
	virtual LRESULT WndProc(UINT msg, WPARAM wp, LPARAM lp);
	// Focusable controls in tab order, depth first.
	void TabList(std::vector<TControl *> &out);
	void LoadedAll();
};

class TGroupBox : public TWinControl
{
protected:
	void CreateWnd() override;
	void PaintFrame(HDC dc);

public:
	explicit TGroupBox(TComponent *owner) : TWinControl(owner) { ParentColor = true; }
	void SetCaption(const UnicodeString &s) override;
	LRESULT WndProc(UINT msg, WPARAM wp, LPARAM lp) override;
};

class TRadioGroup : public TGroupBox
{
	std::vector<HWND> FButtons;
	int FItemIndex = -1;
	void Arrange();

protected:
	void CreateWnd() override;

public:
	TStrings *Items = new TStringList;
	int Columns = 1;
	explicit TRadioGroup(TComponent *owner) : TGroupBox(owner) {}
	~TRadioGroup() { delete Items; }
	int GetItemIndex() { return FItemIndex; }
	void SetItemIndex(int i);
	__declspec(property(get = GetItemIndex, put = SetItemIndex)) int ItemIndex;
	void Command(WORD code, WORD id) override;
	HBRUSH CtlColor(HDC dc, UINT msg) override;
	bool CanFocus() override { return !FButtons.empty(); }
	HWND FocusWindow() override;
};

class TLabel : public TControl
{
	void AdjustBounds();

protected:
	void CreateWnd() override;

public:
	bool AutoSize = true;
	TAlignment Alignment = taLeftJustify;
	explicit TLabel(TComponent *owner) : TControl(owner) { ParentColor = true; }
	void SetCaption(const UnicodeString &s) override;
};

class TEdit : public TControl
{
protected:
	void CreateWnd() override;
	LRESULT NativeMessage(UINT msg, WPARAM wp, LPARAM lp) override;
	UnicodeString FText;

public:
	TEditCharCase CharCase = ecNormal;
	int MaxLength = 0;
	TKeyEvent OnKeyUp;
	TNotifyEvent OnChange;
	explicit TEdit(TComponent *owner) : TControl(owner) { FColor = clWindow; }
	UnicodeString GetText();
	void SetText(const UnicodeString &s);
	__declspec(property(get = GetText, put = SetText)) UnicodeString Text;
	bool CanFocus() override { return true; }
	void Command(WORD code, WORD id) override;
};

class TMemo : public TEdit
{
	class TMemoLines : public TStrings
	{
	public:
		TMemo *Memo;
		explicit TMemoLines(TMemo *m) : Memo(m) {}
		int Add(const UnicodeString &s) override;
		void Clear() override;
		int GetCount() override;
		UnicodeString Get(int index) override;
	};

protected:
	void CreateWnd() override;

public:
	TScrollStyle ScrollBars = ssNone;
	bool WordWrap = true;
	TStrings *Lines = new TMemoLines(this);
	explicit TMemo(TComponent *owner) : TEdit(owner) {}
	~TMemo() { delete Lines; }
};

// Drawn like the TMS TAdvGlowButton that every button in the original was.
class TButton : public TControl
{
	bool FHot = false;
	HFONT FCaptionFont = NULL;
	HFONT CaptionFont();

protected:
	void CreateWnd() override;
	LRESULT NativeMessage(UINT msg, WPARAM wp, LPARAM lp) override;

public:
	explicit TButton(TComponent *owner) : TControl(owner) {}
	~TButton() { if (FCaptionFont) DeleteObject(FCaptionFont); }
	bool CanFocus() override { return true; }
	void Command(WORD code, WORD id) override;
	void DrawItem(DRAWITEMSTRUCT *dis) override;
};

class TCheckBox : public TControl
{
	bool FChecked = false;

protected:
	void CreateWnd() override;

public:
	explicit TCheckBox(TComponent *owner) : TControl(owner) { ParentColor = true; }
	bool GetChecked();
	void SetChecked(bool v);
	__declspec(property(get = GetChecked, put = SetChecked)) bool Checked;
	TCheckBoxState GetState() { return GetChecked() ? cbChecked : cbUnchecked; }
	void SetState(TCheckBoxState s) { SetChecked(s == cbChecked); }
	__declspec(property(get = GetState, put = SetState)) TCheckBoxState State;
	bool CanFocus() override { return true; }
	void Command(WORD code, WORD id) override;
};

class TComboBox : public TControl
{
	int FItemIndex = -1;
	UnicodeString FText;

protected:
	void CreateWnd() override;

public:
	TComboBoxStyle Style = csDropDown;
	int ItemHeight = 13;
	TStrings *Items = new TStringList;
	TNotifyEvent OnChange;
	explicit TComboBox(TComponent *owner) : TControl(owner) { FColor = clWindow; }
	~TComboBox() { delete Items; }
	int GetItemIndex();
	void SetItemIndex(int i);
	__declspec(property(get = GetItemIndex, put = SetItemIndex)) int ItemIndex;
	UnicodeString GetText();
	void SetText(const UnicodeString &s);
	__declspec(property(get = GetText, put = SetText)) UnicodeString Text;
	bool CanFocus() override { return true; }
};

// Drawn like the original's TMS TAdvProgressBar: a lime bar with the percentage on it.
class TProgressBar : public TControl
{
	int FMin = 0, FMax = 100, FPosition = 0;
	HFONT FTextFont = NULL;
	void Paint(HDC dc);
	void Changed();

protected:
	void CreateWnd() override;
	LRESULT NativeMessage(UINT msg, WPARAM wp, LPARAM lp) override;

public:
	explicit TProgressBar(TComponent *owner) : TControl(owner) {}
	~TProgressBar() { if (FTextFont) DeleteObject(FTextFont); }
	int GetMin() { return FMin; }
	void SetMin(int v);
	__declspec(property(get = GetMin, put = SetMin)) int Min;
	int GetMax() { return FMax; }
	void SetMax(int v);
	__declspec(property(get = GetMax, put = SetMax)) int Max;
	int GetPosition() { return FPosition; }
	void SetPosition(int v);
	__declspec(property(get = GetPosition, put = SetPosition)) int Position;
};

class TStringGrid : public TWinControl
{
	std::map<std::pair<int, int>, UnicodeString> FCells;
	std::map<int, int> FColWidths, FRowHeights;
	int FTopRow = 1, FCol = 1, FRow = 1;
	HWND FEditor = NULL;
	WNDPROC FEditorOld = nullptr;
	UnicodeString FEditOrig;
	bool FSettingEditor = false;
	TRect CellRect(int c, int r);
	int VisibleRows();
	void UpdateScroll();
	void Select(int c, int r);
	void ShowEditor(bool selectAll);
	void HideEditor();
	void Paint(HDC dc);
	int MaxTopRow();
	void SetTopRow(int top);
	void PlaceEditor();
	void KeyDown(WORD key);
	static LRESULT CALLBACK EditorProc(HWND, UINT, WPARAM, LPARAM);

protected:
	void CreateWnd() override;

public:
	int ColCount = 5, RowCount = 5, FixedCols = 1, FixedRows = 1;
	int DefaultColWidth = 64, DefaultRowHeight = 24;
	TGridOptions Options = goFixedVertLine | goFixedHorzLine | goVertLine | goHorzLine | goRangeSelect;
	TScrollStyle ScrollBars = ssBoth;
	TCanvas *Canvas = new TCanvas;
	TDrawCellEvent OnDrawCell;
	TSetEditEvent OnSetEditText;
	explicit TStringGrid(TComponent *owner) : TWinControl(owner) { FColor = clWindow; }
	~TStringGrid() { delete Canvas; }

	UnicodeString GetCell(int c, int r);
	void SetCell(int c, int r, const UnicodeString &s);
	__declspec(property(get = GetCell, put = SetCell)) UnicodeString Cells[][];
	int GetColWidth(int c);
	void SetColWidth(int c, int w);
	__declspec(property(get = GetColWidth, put = SetColWidth)) int ColWidths[];
	int GetRowHeight(int r);
	void SetRowHeight(int r, int h);
	__declspec(property(get = GetRowHeight, put = SetRowHeight)) int RowHeights[];
	bool CanFocus() override { return true; }
	LRESULT WndProc(UINT msg, WPARAM wp, LPARAM lp) override;
};

//---------------------------------------------------------------------------
// Menus
class TMenuItem : public TComponent
{
	friend class TMainMenu;
	friend class TPopupMenu;
	friend void AppendMenuItems(HMENU menu, std::vector<TMenuItem *> &items, HWND owner);
	UnicodeString FCaption;
	UINT FId;
	HMENU FMenu = NULL;
	HWND FOwnerWnd = NULL;

public:
	std::vector<TMenuItem *> Items;
	TNotifyEvent OnClick;
	explicit TMenuItem(TComponent *owner);
	void SetParentComponent(TComponent *parent) override;
	UnicodeString GetCaption() { return FCaption; }
	void SetCaption(const UnicodeString &s);
	__declspec(property(get = GetCaption, put = SetCaption)) UnicodeString Caption;
	void Click();
	static TMenuItem *FindById(UINT id);
};

class TMainMenu : public TComponent
{
public:
	int Left = 0, Top = 0; // design-time position only
	std::vector<TMenuItem *> Items;
	explicit TMainMenu(TComponent *owner) : TComponent(owner) {}
	HMENU Build(HWND owner);
};

class TPopupMenu : public TComponent
{
public:
	int Left = 0, Top = 0; // design-time position only
	std::vector<TMenuItem *> Items;
	explicit TPopupMenu(TComponent *owner) : TComponent(owner) {}
	void Popup(HWND owner, int x, int y);
};

//---------------------------------------------------------------------------
// Dialogs
class TSaveDialog : public TComponent
{
public:
	int Left = 0, Top = 0; // design-time position only
	UnicodeString Filter, DefaultExt, FileName, Title, InitialDir;
	explicit TSaveDialog(TComponent *owner) : TComponent(owner) {}
	bool Execute();
};

//---------------------------------------------------------------------------
// Forms
class TForm : public TWinControl
{
	TMainMenu *FMenu = nullptr;
	HWND FLastFocus = NULL;

protected:
	void CreateWnd() override;

public:
	TBorderIcons BorderIcons = biSystemMenu | biMinimize | biMaximize;
	TFormBorderStyle BorderStyle = bsSizeable;
	TPosition Position = poDesigned;
	int ClientWidth = 0, ClientHeight = 0;
	int PixelsPerInch = 96, TextHeight = 13;
	bool OldCreateOrder = false;
	TNotifyEvent OnCreate, OnShow;
	TCloseEvent OnClose;
	explicit TForm(TComponent *owner) : TWinControl(owner) { Visible = false; }
	TMainMenu *GetMenu() { return FMenu; }
	void SetMenu(TMainMenu *m);
	__declspec(property(get = GetMenu, put = SetMenu)) TMainMenu *Menu;
	void Show();
	void DoCreate();
	void TabNext(HWND from, bool back);
	LRESULT WndProc(UINT msg, WPARAM wp, LPARAM lp) override;
};

//---------------------------------------------------------------------------
// Streams
enum { soFromBeginning, soFromCurrent, soFromEnd };
const unsigned short fmCreate = 0xFF00, fmOpenRead = 0, fmOpenWrite = 1, fmOpenReadWrite = 2;

class TStream : public TObject
{
public:
	virtual int Read(void *buffer, int count) = 0;
	virtual int Write(const void *buffer, int count) = 0;
	virtual int Seek(int offset, int origin) = 0;
	virtual void SetSize(int size) = 0;
	int GetPosition() { return Seek(0, soFromCurrent); }
	void SetPosition(int p) { Seek(p, soFromBeginning); }
	__declspec(property(get = GetPosition, put = SetPosition)) int Position;
	int GetSize();
	__declspec(property(get = GetSize, put = SetSize)) int Size;
	void ReadBuffer(void *buffer, int count);
	void WriteBuffer(const void *buffer, int count);
};

class TMemoryStream : public TStream
{
	char *FData = nullptr;
	int FSize = 0, FCapacity = 0, FPosition = 0;
	void SetCapacity(int c);

public:
	~TMemoryStream() { free(FData); }
	void *Memory() { return FData; }
	int Read(void *buffer, int count) override;
	int Write(const void *buffer, int count) override;
	int Seek(int offset, int origin) override;
	void SetSize(int size) override;
	void Clear() { SetSize(0); }
	void LoadFromFile(const UnicodeString &name);
	void SaveToFile(const UnicodeString &name);
};

class THandleStream : public TStream
{
protected:
	HANDLE FHandle = INVALID_HANDLE_VALUE;

public:
	int Read(void *buffer, int count) override;
	int Write(const void *buffer, int count) override;
	int Seek(int offset, int origin) override;
	void SetSize(int size) override;
};

class TFileStream : public THandleStream
{
public:
	TFileStream(const UnicodeString &name, unsigned short mode);
	~TFileStream();
};

//---------------------------------------------------------------------------
// Application
class TApplication : public TComponent
{
	TForm *FMainForm = nullptr;
	bool FTerminated = false;
	bool Dispatch(MSG &msg);

public:
	UnicodeString Title;
	TApplication() : TComponent(nullptr) {}
	void Initialize();
	template <class T> void CreateForm(T *, T **ref)
	{
		TForm *f = NewForm<T>(this, ref);
		if (!FMainForm)
			FMainForm = f;
	}
	TForm *GetMainForm() { return FMainForm; }
	__declspec(property(get = GetMainForm)) TForm *MainForm;
	bool GetTerminated() { return FTerminated; }
	__declspec(property(get = GetTerminated)) bool Terminated;
	void Run();
	void ProcessMessages();
	void Terminate() { FTerminated = true; PostQuitMessage(0); }
	void ShowException(Exception *e);
	HWND OwnerWindow();
};
extern TApplication *Application;

// Runs an event handler; a VCL Exception it throws is shown in a message box, as the VCL does.
template <class F, class... A> inline void Fire(const F &f, A &&...a)
{
	if (!f)
		return;
	try
	{
		f(std::forward<A>(a)...);
	}
	catch (Exception &e)
	{
		Application->ShowException(&e);
	}
}

#endif
