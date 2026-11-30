//---------------------------------------------------------------------------
#ifndef BreakH
#define BreakH
//---------------------------------------------------------------------------
#include <System.Classes.hpp>
#include <Vcl.Controls.hpp>
#include <Vcl.StdCtrls.hpp>
#include <Vcl.Forms.hpp>
#include <Vcl.Grids.hpp>
//---------------------------------------------------------------------------
// Break Point page: set and read a data breakpoint, follow a pointer chain, add two hex numbers and convert
// between a double and its 64-bit hex form.
class TBreakForm : public TForm
{
__published:	// IDE-managed Components
	TGroupBox *PageGroup;
	TEdit *BreakAddressEdit;
	TComboBox *BreakTypeCombo;
	TComboBox *BreakSizeCombo;
	TComboBox *CurrentTypeCombo;
	TStringGrid *ChainGrid;
	TEdit *CalcBaseEdit;
	TEdit *CalcOffsetEdit;
	TEdit *CalcResultEdit;
	TLabel *PlusLabel;
	TLabel *EqualsLabel;
	TEdit *DoubleHexEdit;
	TButton *SetButton;
	TButton *ReadTypeButton;
	TButton *CalcButton;
	TButton *DoubleToHexButton;
	TButton *HexToDoubleButton;
	TButton *ReadChainButton;
	void __fastcall FormCreate(TObject *Sender);
	void __fastcall ChainGridDrawCell(TObject *Sender, int ACol, int ARow, TRect &Rect, TGridDrawState State);
	void __fastcall SetButtonClick(TObject *Sender);
	void __fastcall ReadTypeButtonClick(TObject *Sender);
	void __fastcall CalcButtonClick(TObject *Sender);
	void __fastcall DoubleToHexButtonClick(TObject *Sender);
	void __fastcall HexToDoubleButtonClick(TObject *Sender);
	void __fastcall ReadChainButtonClick(TObject *Sender);
private:	// User declarations
	unsigned int ReadDword(unsigned int addr);
public:		// User declarations
	__fastcall TBreakForm(TComponent* Owner);
};
//---------------------------------------------------------------------------
extern PACKAGE TBreakForm *BreakForm;
//---------------------------------------------------------------------------
#endif
