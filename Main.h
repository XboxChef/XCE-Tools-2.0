//---------------------------------------------------------------------------
#ifndef MainH
#define MainH
//---------------------------------------------------------------------------
#include <System.Classes.hpp>
#include <Vcl.Controls.hpp>
#include <Vcl.StdCtrls.hpp>
#include <Vcl.Forms.hpp>
#include <Vcl.Menus.hpp>
//---------------------------------------------------------------------------
// The main window. Each page (Search 1, Search 2, Memory, Allocate, BreakPoint) is a separate form whose
// PageGroup holds the whole page; the menu moves the chosen PageGroup into this window.
class TMainForm : public TForm
{
__published:	// IDE-managed Components
	TMainMenu *MainMenu;
	TMenuItem *Search1Item;
	TMenuItem *MemoryItem;
	TMenuItem *AllocateItem;
	TMenuItem *Search2Item;
	TMenuItem *StopItem;
	TMenuItem *BreakPointItem;
	void __fastcall MemoryItemClick(TObject *Sender);
	void __fastcall FormShow(TObject *Sender);
	void __fastcall FormCreate(TObject *Sender);
	void __fastcall FormClose(TObject *Sender, TCloseAction &Action);
	void __fastcall AllocateItemClick(TObject *Sender);
	void __fastcall Search1ItemClick(TObject *Sender);
	void __fastcall Search2ItemClick(TObject *Sender);
	void __fastcall StopItemClick(TObject *Sender);
	void __fastcall BreakPointItemClick(TObject *Sender);
private:	// User declarations
public:		// User declarations
	__fastcall TMainForm(TComponent* Owner);
};
//---------------------------------------------------------------------------
extern PACKAGE TMainForm *MainForm;
//---------------------------------------------------------------------------
#endif
