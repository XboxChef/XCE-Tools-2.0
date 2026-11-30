//---------------------------------------------------------------------------
#ifndef SearchH
#define SearchH
//---------------------------------------------------------------------------
#include <System.Classes.hpp>
#include <Vcl.Controls.hpp>
#include <Vcl.StdCtrls.hpp>
#include <Vcl.Forms.hpp>
#include <Vcl.ExtCtrls.hpp>
#include <Vcl.ComCtrls.hpp>
//---------------------------------------------------------------------------
// Search 1 page: a value scanner. Init dumps the address range to S00.bin, then each search button narrows the
// hits (1/2/4-byte integers, floats and doubles). Hits are written to S00_<pass>.<part> files and the first
// "Display" hits of each type are listed in the memos.
class TSearchForm : public TForm
{
__published:	// IDE-managed Components
	TGroupBox *PageGroup;
	TLabel *RangeLabel;
	TEdit *RangeStartEdit;
	TLabel *RangeDashLabel;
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
	TMemo *OneByteResultsMemo;
	TRadioGroup *ResultGroup;
	TLabel *DisplayLabel;
	TEdit *DisplayEdit;
	TLabel *StatusLabel;
	TLabel *OneByteLabel;
	TLabel *OneByteCountLabel;
	TLabel *TwoBytesLabel;
	TLabel *TwoBytesCountLabel;
	TLabel *FourBytesLabel;
	TLabel *FourBytesCountLabel;
	TLabel *FloatLabel;
	TLabel *FloatCountLabel;
	TMemo *TwoBytesResultsMemo;
	TMemo *FourBytesResultsMemo;
	TMemo *FloatResultsMemo;
	TCheckBox *RedumpCheck;
	TCheckBox *XboxCheck;
	TMemo *DoubleResultsMemo;
	TLabel *DoubleLabel;
	TLabel *DoubleCountLabel;
	TCheckBox *DoubleCheck;
	TButton *InitButton;
	TButton *ExactButton;
	TButton *ChangedButton;
	TButton *UnchangedButton;
	TButton *IncreasedButton;
	TButton *DecreasedButton;
	TButton *IncreasedByButton;
	TButton *DecreasedByButton;
	TButton *ChangedByButton;
	TButton *StopButton;
	TButton *SameAsInitButton;
	TButton *RangeButton;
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
	__fastcall TSearchForm(TComponent* Owner);
};
//---------------------------------------------------------------------------
extern PACKAGE TSearchForm *SearchForm;
//---------------------------------------------------------------------------
#endif
