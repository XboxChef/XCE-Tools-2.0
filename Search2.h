//---------------------------------------------------------------------------
#ifndef Search2H
#define Search2H
//---------------------------------------------------------------------------
#include <System.Classes.hpp>
#include <Vcl.Controls.hpp>
#include <Vcl.StdCtrls.hpp>
#include <Vcl.Forms.hpp>
#include <Vcl.ExtCtrls.hpp>
#include <Vcl.ComCtrls.hpp>
//---------------------------------------------------------------------------
// Search 2 page: a second, independent copy of the Search 1 scanner with its own state and files (S01.bin,
// S01_<pass>.<part>). Init can start from Search 1's Init dump and range ("From Search 1").
class TSearch2Form : public TForm
{
__published:	// IDE-managed Components
	TGroupBox *PageGroup;
	TLabel *RangeLabel;
	TLabel *RangeDashLabel;
	TLabel *DisplayLabel;
	TLabel *StatusLabel;
	TLabel *OneByteLabel;
	TLabel *OneByteCountLabel;
	TLabel *TwoBytesLabel;
	TLabel *TwoBytesCountLabel;
	TLabel *FourBytesLabel;
	TLabel *FourBytesCountLabel;
	TLabel *FloatLabel;
	TLabel *FloatCountLabel;
	TEdit *RangeStartEdit;
	TEdit *RangeEndEdit;
	TGroupBox *SizeGroup;
	TCheckBox *OneByteCheck;
	TCheckBox *FourBytesCheck;
	TCheckBox *TwoBytesCheck;
	TCheckBox *FloatCheck;
	TGroupBox *CompareGroup;
	TEdit *ExactEdit;
	TEdit *ChangeByEdit;
	TEdit *RangeLowEdit;
	TEdit *RangeHighEdit;
	TCheckBox *HexCheck;
	TCheckBox *RedumpCheck;
	TMemo *OneByteResultsMemo;
	TRadioGroup *ResultGroup;
	TEdit *DisplayEdit;
	TMemo *TwoBytesResultsMemo;
	TMemo *FloatResultsMemo;
	TMemo *FourBytesResultsMemo;
	TCheckBox *FromSearch1Check;
	TCheckBox *XboxCheck;
	TCheckBox *DoubleCheck;
	TLabel *DoubleLabel;
	TLabel *DoubleCountLabel;
	TMemo *DoubleResultsMemo;
	TButton *InitButton;
	TButton *ExactButton;
	TButton *ChangedButton;
	TButton *UnchangedButton;
	TButton *IncreasedButton;
	TButton *DecreasedButton;
	TButton *IncreasedByButton;
	TButton *DecreasedByButton;
	TButton *ChangedByButton;
	TButton *RangeButton;
	TButton *StopButton;
	TButton *SameAsInitButton;
	TProgressBar *ProgressBar;
	void __fastcall ResultGroupClick(TObject *Sender);
	void __fastcall InitButtonClick(TObject *Sender);
	void __fastcall ExactButtonClick(TObject *Sender);
	void __fastcall ChangedButtonClick(TObject *Sender);
	void __fastcall UnchangedButtonClick(TObject *Sender);
	void __fastcall IncreasedButtonClick(TObject *Sender);
	void __fastcall DecreasedButtonClick(TObject *Sender);
	void __fastcall IncreasedByButtonClick(TObject *Sender);
	void __fastcall DecreasedByButtonClick(TObject *Sender);
	void __fastcall ChangedByButtonClick(TObject *Sender);
	void __fastcall RangeButtonClick(TObject *Sender);
	void __fastcall StopButtonClick(TObject *Sender);
	void __fastcall SameAsInitButtonClick(TObject *Sender);
private:	// User declarations
	bool BeginSearch(unsigned char mode);
	void EndSearch();
	void ReadValue(TEdit *Edit, unsigned int *Value, double *DValue);
	void ClearMemos();
	void SearchFirstByValue();
	void SearchFirstRelative();
	void SearchNext();
	void SearchSameAsInit();
public:		// User declarations
	__fastcall TSearch2Form(TComponent* Owner);
};
//---------------------------------------------------------------------------
extern PACKAGE TSearch2Form *Search2Form;
//---------------------------------------------------------------------------
#endif
