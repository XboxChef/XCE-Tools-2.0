//---------------------------------------------------------------------------
#ifndef AllocateH
#define AllocateH
//---------------------------------------------------------------------------
#include <System.Classes.hpp>
#include <Vcl.Controls.hpp>
#include <Vcl.StdCtrls.hpp>
#include <Vcl.Forms.hpp>
#include <Vcl.Dialogs.hpp>
#include <Vcl.ComCtrls.hpp>
//---------------------------------------------------------------------------
// Allocate page: lists the console's committed memory regions and dumps an address range to a file.
class TAllocateForm : public TForm
{
__published:	// IDE-managed Components
	TGroupBox *PageGroup;
	TSaveDialog *SaveDialog;
	TGroupBox *DumpGroup;
	TLabel *StartLabel;
	TEdit *DumpStartEdit;
	TLabel *EndLabel;
	TEdit *DumpEndEdit;
	TLabel *StatusLabel;
	TMemo *RegionsMemo;
	TButton *ScanButton;
	TButton *DumpButton;
	TProgressBar *ProgressBar;
	void __fastcall ScanButtonClick(TObject *Sender);
	void __fastcall DumpButtonClick(TObject *Sender);
private:	// User declarations
public:		// User declarations
	__fastcall TAllocateForm(TComponent* Owner);
};
//---------------------------------------------------------------------------
extern PACKAGE TAllocateForm *AllocateForm;
//---------------------------------------------------------------------------
#endif
