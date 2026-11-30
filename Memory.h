//---------------------------------------------------------------------------
#ifndef MemoryH
#define MemoryH
//---------------------------------------------------------------------------
#include <System.Classes.hpp>
#include <Vcl.Controls.hpp>
#include <Vcl.StdCtrls.hpp>
#include <Vcl.Forms.hpp>
#include <Vcl.Grids.hpp>
#include <Vcl.Menus.hpp>
//---------------------------------------------------------------------------
// Memory page: a 16 x 16 hex view of 256 bytes of console memory that can be edited and written back, plus
// a small number converter.
class TMemoryForm : public TForm
{
__published:	// IDE-managed Components
	TGroupBox *PageGroup;
	TLabel *AddressLabel;
	TStringGrid *MemoryGrid;
	TEdit *AddressEdit;
	TGroupBox *ConvertGroup;
	TEdit *ConvertEdit;
	TPopupMenu *GridPopupMenu;
	TMenuItem *ToTableItem;
	TButton *PageUpButton;
	TButton *PageDownButton;
	TButton *ReadButton;
	TButton *WriteButton;
	TButton *HexToDecButton;
	TButton *FloatToHexButton;
	TButton *DecToHexButton;
	TButton *HexToFloatButton;
	void __fastcall FormCreate(TObject *Sender);
	void __fastcall AddressEditKeyUp(TObject *Sender, WORD &Key, TShiftState Shift);
	void __fastcall MemoryGridDrawCell(TObject *Sender, int ACol, int ARow, TRect &Rect, TGridDrawState State);
	void __fastcall MemoryGridSetEditText(TObject *Sender, int ACol, int ARow, const UnicodeString Value);
	void __fastcall PageUpButtonClick(TObject *Sender);
	void __fastcall PageDownButtonClick(TObject *Sender);
	void __fastcall ReadButtonClick(TObject *Sender);
	void __fastcall WriteButtonClick(TObject *Sender);
	void __fastcall DecToHexButtonClick(TObject *Sender);
	void __fastcall HexToDecButtonClick(TObject *Sender);
	void __fastcall FloatToHexButtonClick(TObject *Sender);
	void __fastcall HexToFloatButtonClick(TObject *Sender);
private:	// User declarations
	void ShowBytes();
	unsigned int GetAddress();
public:		// User declarations
	__fastcall TMemoryForm(TComponent* Owner);
};
//---------------------------------------------------------------------------
extern PACKAGE TMemoryForm *MemoryForm;
//---------------------------------------------------------------------------
#endif
