//---------------------------------------------------------------------------
#include <vcl.h>
#include <string.h>
#pragma hdrstop

#include "Search2.h"
#include "Search.h"
#include "Xbdm.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"
TSearch2Form *Search2Form;

//---------------------------------------------------------------------------
// Page state. 0 = not initialised (or stopped), 1 = ready, 2 = busy; the Stop button sets 0, which also ends a
// running dump or search at its next step.
static unsigned char SearchState = 0;
// The current search; Init sets Start/End and resets Pass, each search button sets Mode, Use and the values.
static TSearchCond Cond;
// Hits per TValueType, shown next to the type names.
static unsigned int Count[5];

// A result part file is written out once it holds this many bytes; its memory stream is sized to PartCapacity
// up front, as in the original (about 433 MB).
static const unsigned int PartLimit = 0x1B000000;
static const unsigned int PartCapacity = 0x1B100000;

//---------------------------------------------------------------------------
// Hit records of one search pass: type byte (TValueType), console address, value (1, 2, 4, 4 or 8 bytes, host
// byte order). They are collected in memory and saved as S01_<pass>.<part>, starting a new part file when one
// is full.
namespace {
class TResultFile
{
public:
	explicit TResultFile(unsigned char pass)
		: Stream(new TMemoryStream), Used(0), Part(0), Pass(pass)
	{
		Name = PartName();
		Stream->Position = 0;
		Stream->Size = PartCapacity;
	}
	~TResultFile()
	{
		delete Stream;
	}
	// Called at the top of every address step, before that step's hits are added.
	void CheckFull()
	{
		if (Used >= PartLimit)
		{
			Stream->Size = Used;
			Stream->SaveToFile(Name);
			Stream->Position = 0;
			Stream->Size = PartCapacity;
			Part++;
			Used = 0;
			Name = PartName();
		}
	}
	void Add(unsigned char type, unsigned int addr, const void *value, int size)
	{
		Used += 5 + size;
		Stream->Write(&type, 1);
		Stream->Write(&addr, 4);
		Stream->Write(value, size);
	}
	// Saves what is left (nothing when the last part is empty).
	void Finish()
	{
		if (Used != 0)
		{
			Stream->Size = Used;
			Stream->SaveToFile(Name);
		}
	}
private:
	UnicodeString PartName() const
	{
		return UnicodeString().sprintf(L"S01_%02d.%02d", Pass, Part);
	}
	TMemoryStream *Stream;
	unsigned int Used;
	unsigned char Part;
	unsigned char Pass;
	UnicodeString Name;
};
} // namespace

//---------------------------------------------------------------------------
static float BitsToFloat(unsigned int u)
{
	float f;
	memcpy(&f, &u, sizeof f);
	return f;
}

static double BytesToDouble(const unsigned char *b)
{
	double d;
	memcpy(&d, b, sizeof d);
	return d;
}

static unsigned int BytesToDword(const unsigned char *b)
{
	unsigned int u;
	memcpy(&u, b, sizeof u);
	return u;
}

//---------------------------------------------------------------------------
__fastcall TSearch2Form::TSearch2Form(TComponent* Owner)
	: TForm(Owner)
{
}
//---------------------------------------------------------------------------
// Result: show the memo of the chosen value type.
void __fastcall TSearch2Form::ResultGroupClick(TObject *Sender)
{
	switch (ResultGroup->ItemIndex)
	{
	case 0:  OneByteResultsMemo->BringToFront(); break;
	case 1:  TwoBytesResultsMemo->BringToFront(); break;
	case 2:  FourBytesResultsMemo->BringToFront(); break;
	case 3:  FloatResultsMemo->BringToFront(); break;
	default: DoubleResultsMemo->BringToFront(); break;
	}
}
//---------------------------------------------------------------------------
// Init: with "From Search 1" ticked, take Search 1's Init dump (S00.bin) and range; otherwise optionally dump
// the range to S01.bin ("Re-Dump"). Then start a new search over RangeStartEdit..RangeEndEdit.
void __fastcall TSearch2Form::InitButtonClick(TObject *Sender)
{
	if (SearchState == 2)
		return;
	SearchState = 2;
	StatusLabel->Caption = L"Dumping...";
	SetCurrentDir(StartDir);
	if (FromSearch1Check->Checked)
	{
		if (CopyFile(L"S00.bin", L"S01.bin", FALSE))
		{
			RangeStartEdit->Text = SearchForm->RangeStartEdit->Text;
			RangeEndEdit->Text = SearchForm->RangeEndEdit->Text;
		}
		else
			ShowMessage(L"No Init file");
	}
	else if (RedumpCheck->Checked)
	{
		unsigned int addr = (unsigned int)(L"0x" + RangeStartEdit->Text).ToInt();
		// Same chunking as the Allocate page: 16 MB in the 0xC0000000-0xDFFFFFFF range, 64 KB elsewhere.
		const unsigned int chunk = (addr >= 0xC0000000 && addr < 0xE0000000) ? 0x1000000 : 0x10000;
		unsigned char *buf = new unsigned char[chunk];
		unsigned int left = (unsigned int)(L"0x" + RangeEndEdit->Text).ToInt() - addr;
		TFileStream *file = new TFileStream(L"S01.bin", fmCreate);
		ProgressBar->Max = (int)((left + chunk - 1) / chunk);
		ProgressBar->Position = 0;
		while (left != 0 && SearchState == 2)
		{
			Application->ProcessMessages();
			const unsigned int n = (left <= chunk) ? left : chunk;
			if (pDmGetMemory((const void *)addr, n, buf, NULL) < 0)
				memset(buf, 0, n);
			file->Write(buf, n);
			addr += n;
			left -= n;
			ProgressBar->Position = ProgressBar->Position + 1;
		}
		delete file;
		delete[] buf;
	}
	StatusLabel->Caption = L"OK";
	Cond.Pass = 0;
	Cond.Start = (unsigned int)(L"0x" + RangeStartEdit->Text).ToInt();
	Cond.End = (unsigned int)(L"0x" + RangeEndEdit->Text).ToInt();
	memset(Count, 0, sizeof Count);
	NoByteSwap = XboxCheck->Checked;
	SearchState = 1;
}
//---------------------------------------------------------------------------
// Common start of the search buttons: only when Init has run and nothing is busy.
bool TSearch2Form::BeginSearch(unsigned char mode)
{
	if (SearchState != 1)
		return false;
	SearchState = 2;
	Cond.Mode = mode;
	Cond.Use[vt8] = OneByteCheck->Checked;
	Cond.Use[vt16] = TwoBytesCheck->Checked;
	Cond.Use[vt32] = FourBytesCheck->Checked;
	Cond.Use[vtFloat] = FloatCheck->Checked;
	Cond.Use[vtDouble] = DoubleCheck->Checked;
	return true;
}
//---------------------------------------------------------------------------
void TSearch2Form::EndSearch()
{
	OneByteCountLabel->Caption = UnicodeString(Count[vt8]);
	TwoBytesCountLabel->Caption = UnicodeString(Count[vt16]);
	FourBytesCountLabel->Caption = UnicodeString(Count[vt32]);
	FloatCountLabel->Caption = UnicodeString(Count[vtFloat]);
	DoubleCountLabel->Caption = UnicodeString(Count[vtDouble]);
	SearchState = 1;
}
//---------------------------------------------------------------------------
// Reads a search value: Value[2] the 32-bit value, Value[3] the float bits, Value[0]/[1] the low byte and word,
// DValue the double. With "Hex" ticked the text is a hex integer; otherwise a decimal number, truncated for
// the integer sizes.
void TSearch2Form::ReadValue(TEdit *Edit, unsigned int *Value, double *DValue)
{
	float f;
	if (HexCheck->Checked)
	{
		const int i = (L"0x" + Edit->Text).ToInt();
		Value[2] = (unsigned int)i;
		f = (float)i;
		*DValue = (double)i;
	}
	else
	{
		const double d = Edit->Text.ToDouble();
		Value[2] = (unsigned int)(__int64)d;
		f = (float)d;
		*DValue = d;
	}
	memcpy(&Value[3], &f, sizeof f);
	Value[0] = (unsigned char)Value[2];
	Value[1] = (unsigned short)Value[2];
}
//---------------------------------------------------------------------------
// Exact: value in ExactEdit.
void __fastcall TSearch2Form::ExactButtonClick(TObject *Sender)
{
	if (!BeginSearch(smExact))
		return;
	ReadValue(ExactEdit, Cond.Value1, &Cond.DValue1);
	if (Cond.Pass != 0)
		SearchNext();
	else
		SearchFirstByValue();
	EndSearch();
}
//---------------------------------------------------------------------------
// Change, Un Change, Inc, Dec: compared with the previous values (with the Init dump on the first pass).
void __fastcall TSearch2Form::ChangedButtonClick(TObject *Sender)
{
	if (!BeginSearch(smChanged))
		return;
	if (Cond.Pass != 0)
		SearchNext();
	else
		SearchFirstRelative();
	EndSearch();
}
//---------------------------------------------------------------------------
// Un Change, and Same as Init (SameAsInitButton), which compares with the Init dump instead of the last pass.
void __fastcall TSearch2Form::UnchangedButtonClick(TObject *Sender)
{
	if (!BeginSearch(smUnchanged))
		return;
	if (Cond.Pass != 0)
	{
		if (Sender == SameAsInitButton)
			SearchSameAsInit();
		else
			SearchNext();
	}
	else
	{
		SearchFirstRelative();
	}
	EndSearch();
}
//---------------------------------------------------------------------------
void __fastcall TSearch2Form::IncreasedButtonClick(TObject *Sender)
{
	if (!BeginSearch(smIncreased))
		return;
	if (Cond.Pass != 0)
		SearchNext();
	else
		SearchFirstRelative();
	EndSearch();
}
//---------------------------------------------------------------------------
void __fastcall TSearch2Form::DecreasedButtonClick(TObject *Sender)
{
	if (!BeginSearch(smDecreased))
		return;
	if (Cond.Pass != 0)
		SearchNext();
	else
		SearchFirstRelative();
	EndSearch();
}
//---------------------------------------------------------------------------
// Inc By, Dec By, Change By: amount in ChangeByEdit.
void __fastcall TSearch2Form::IncreasedByButtonClick(TObject *Sender)
{
	if (!BeginSearch(smIncreasedBy))
		return;
	ReadValue(ChangeByEdit, Cond.Value1, &Cond.DValue1);
	if (Cond.Pass != 0)
		SearchNext();
	else
		SearchFirstRelative();
	EndSearch();
}
//---------------------------------------------------------------------------
void __fastcall TSearch2Form::DecreasedByButtonClick(TObject *Sender)
{
	if (!BeginSearch(smDecreasedBy))
		return;
	ReadValue(ChangeByEdit, Cond.Value1, &Cond.DValue1);
	if (Cond.Pass != 0)
		SearchNext();
	else
		SearchFirstRelative();
	EndSearch();
}
//---------------------------------------------------------------------------
void __fastcall TSearch2Form::ChangedByButtonClick(TObject *Sender)
{
	if (!BeginSearch(smChangedBy))
		return;
	ReadValue(ChangeByEdit, Cond.Value1, &Cond.DValue1);
	if (Cond.Pass != 0)
		SearchNext();
	else
		SearchFirstRelative();
	EndSearch();
}
//---------------------------------------------------------------------------
// Range: RangeLowEdit <= value <= RangeHighEdit.
void __fastcall TSearch2Form::RangeButtonClick(TObject *Sender)
{
	if (!BeginSearch(smBetween))
		return;
	ReadValue(RangeLowEdit, Cond.Value1, &Cond.DValue1);
	ReadValue(RangeHighEdit, Cond.Value2, &Cond.DValue2);
	if (Cond.Pass != 0)
		SearchNext();
	else
		SearchFirstByValue();
	EndSearch();
}
//---------------------------------------------------------------------------
// Stop.
void __fastcall TSearch2Form::StopButtonClick(TObject *Sender)
{
	SearchState = 0;
}
//---------------------------------------------------------------------------
// Same as Init.
void __fastcall TSearch2Form::SameAsInitButtonClick(TObject *Sender)
{
	UnchangedButtonClick(Sender);
}
//---------------------------------------------------------------------------
void TSearch2Form::ClearMemos()
{
	OneByteResultsMemo->Lines->Clear();
	TwoBytesResultsMemo->Lines->Clear();
	FourBytesResultsMemo->Lines->Clear();
	FloatResultsMemo->Lines->Clear();
	DoubleResultsMemo->Lines->Clear();
}
//---------------------------------------------------------------------------
// First pass of Exact and Range: test every value in the Init dump (S01.bin).
void TSearch2Form::SearchFirstByValue()
{
	TMemoryStream *dump = new TMemoryStream;
	StatusLabel->Caption = L"Searching...";
	SetCurrentDir(StartDir);
	ClearMemos();
	dump->LoadFromFile(L"S01.bin");
	const unsigned int limit = (unsigned int)DisplayEdit->Text.ToInt();
	TResultFile out(Cond.Pass);
	ProgressBar->Max = (int)((Cond.End - Cond.Start) >> 16);
	ProgressBar->Position = 0;

	unsigned int step = 0;
	unsigned char cur[4];
	unsigned char dbl[8];	// keeps its high half when the read past the end of the dump fails
	for (unsigned int addr = Cond.Start; addr < Cond.End && SearchState == 2; addr += 4)
	{
		Application->ProcessMessages();
		out.CheckFull();
		dump->Read(cur, 4);

		if (Cond.Use[vt8])
		{
			for (unsigned int k = 0; k < 4; k++)
			{
				if (CompareInt(&Cond, vt8, 0, cur[k]))
				{
					Count[vt8]++;
					out.Add(vt8, addr + k, &cur[k], 1);
					if (Count[vt8] <= limit)
					{
						if (HexCheck->Checked)
							OneByteResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %02X", Count[vt8], addr + k, cur[k]));
						else
							OneByteResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %u", Count[vt8], addr + k, cur[k]));
					}
				}
			}
		}
		if (Cond.Use[vt16])
		{
			for (unsigned int k = 0; k < 2; k++)
			{
				unsigned char w[4];
				memcpy(w, cur, 4);
				Swap16(&w[2 * k]);
				unsigned short v;
				memcpy(&v, &w[2 * k], 2);
				if (CompareInt(&Cond, vt16, 0, v))
				{
					Count[vt16]++;
					out.Add(vt16, addr + 2 * k, &v, 2);
					if (Count[vt16] <= limit)
					{
						if (HexCheck->Checked)
							TwoBytesResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %04X", Count[vt16], addr + 2 * k, v));
						else
							TwoBytesResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %u", Count[vt16], addr + 2 * k, v));
					}
				}
			}
		}
		if (Cond.Use[vt32])
		{
			unsigned int v = BytesToDword(cur);
			Swap32(&v);
			if (CompareInt(&Cond, vt32, 0, v))
			{
				Count[vt32]++;
				out.Add(vt32, addr, &v, 4);
				if (Count[vt32] <= limit)
				{
					if (HexCheck->Checked)
						FourBytesResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %08X", Count[vt32], addr, v));
					else
						FourBytesResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %u", Count[vt32], addr, v));
				}
			}
		}
		if (Cond.Use[vtFloat])
		{
			unsigned int v = BytesToDword(cur);
			Swap32(&v);
			const float f = BitsToFloat(v);
			if (CompareFloat(&Cond, 0.0f, f))
			{
				Count[vtFloat]++;
				out.Add(vtFloat, addr, &v, 4);
				if (Count[vtFloat] <= limit)
					FloatResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %f", Count[vtFloat], addr, (double)f));
			}
		}
		if (Cond.Use[vtDouble])
		{
			// The 8 bytes at addr: these 4 and the next 4 (read ahead, then the stream steps back).
			dump->Read(&dbl[4], 4);
			dump->Position = dump->Position - 4;
			memcpy(dbl, cur, 4);
			Swap64(dbl);
			const double d = BytesToDouble(dbl);
			if (CompareDouble(&Cond, 0.0, d))
			{
				Count[vtDouble]++;
				out.Add(vtDouble, addr, dbl, 8);
				if (Count[vtDouble] <= limit)
					DoubleResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %f", Count[vtDouble], addr, d));
			}
		}

		step += 4;
		if (step >= 0x10000)
		{
			ProgressBar->Position = ProgressBar->Position + 1;
			step = 0;
		}
	}
	out.Finish();
	delete dump;
	Cond.Pass++;
	StatusLabel->Caption = L"OK";
}
//---------------------------------------------------------------------------
// First pass of the relative searches: dump the range now and compare each value with the Init dump.
void TSearch2Form::SearchFirstRelative()
{
	TMemoryStream *now = new TMemoryStream;
	StatusLabel->Caption = L"Dumping...";
	SetCurrentDir(StartDir);
	{
		unsigned int addr = Cond.Start;
		const unsigned int chunk = (addr >= 0xC0000000 && addr < 0xE0000000) ? 0x1000000 : 0x10000;
		unsigned char *buf = new unsigned char[chunk];
		unsigned int left = Cond.End - Cond.Start;
		now->Size = left;
		ProgressBar->Max = (int)((left + chunk - 1) / chunk);
		ProgressBar->Position = 0;
		while (left != 0 && SearchState == 2)
		{
			Application->ProcessMessages();
			const unsigned int n = (left <= chunk) ? left : chunk;
			if (pDmGetMemory((const void *)addr, n, buf, NULL) < 0)
				memset(buf, 0, n);
			now->Write(buf, n);
			addr += n;
			left -= n;
			ProgressBar->Position = ProgressBar->Position + 1;
		}
		now->Position = 0;
		delete[] buf;
	}
	StatusLabel->Caption = L"OK";

	TMemoryStream *init = new TMemoryStream;
	StatusLabel->Caption = L"Searching...";
	ClearMemos();
	init->LoadFromFile(L"S01.bin");
	const unsigned int limit = (unsigned int)DisplayEdit->Text.ToInt();
	TResultFile out(Cond.Pass);
	ProgressBar->Max = (int)((Cond.End - Cond.Start) >> 16);
	ProgressBar->Position = 0;

	unsigned int step = 0;
	unsigned char was[4], cur[4];
	unsigned char dwas[8], dcur[8];
	for (unsigned int addr = Cond.Start; addr < Cond.End && SearchState == 2; addr += 4)
	{
		Application->ProcessMessages();
		out.CheckFull();
		init->Read(was, 4);
		now->Read(cur, 4);

		if (Cond.Use[vt8])
		{
			for (unsigned int k = 0; k < 4; k++)
			{
				if (CompareInt(&Cond, vt8, was[k], cur[k]))
				{
					Count[vt8]++;
					out.Add(vt8, addr + k, &cur[k], 1);
					if (Count[vt8] <= limit)
					{
						if (HexCheck->Checked)
							OneByteResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %02X >> %02X", Count[vt8], addr + k, was[k], cur[k]));
						else
							OneByteResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %u >> %u", Count[vt8], addr + k, was[k], cur[k]));
					}
				}
			}
		}
		if (Cond.Use[vt16])
		{
			for (unsigned int k = 0; k < 2; k++)
			{
				unsigned char wn[4], wo[4];
				memcpy(wn, cur, 4);
				memcpy(wo, was, 4);
				Swap16(&wn[2 * k]);
				Swap16(&wo[2 * k]);
				unsigned short newValue, oldValue;
				memcpy(&newValue, &wn[2 * k], 2);
				memcpy(&oldValue, &wo[2 * k], 2);
				if (CompareInt(&Cond, vt16, oldValue, newValue))
				{
					Count[vt16]++;
					out.Add(vt16, addr + 2 * k, &newValue, 2);
					if (Count[vt16] <= limit)
					{
						if (HexCheck->Checked)
							TwoBytesResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %04X >> %04X", Count[vt16], addr + 2 * k, oldValue, newValue));
						else
							TwoBytesResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %u >> %u", Count[vt16], addr + 2 * k, oldValue, newValue));
					}
				}
			}
		}
		if (Cond.Use[vt32])
		{
			unsigned int newValue = BytesToDword(cur), oldValue = BytesToDword(was);
			Swap32(&newValue);
			Swap32(&oldValue);
			if (CompareInt(&Cond, vt32, oldValue, newValue))
			{
				Count[vt32]++;
				out.Add(vt32, addr, &newValue, 4);
				if (Count[vt32] <= limit)
				{
					if (HexCheck->Checked)
						FourBytesResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %08X >> %08X", Count[vt32], addr, oldValue, newValue));
					else
						FourBytesResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %u >> %u", Count[vt32], addr, oldValue, newValue));
				}
			}
		}
		if (Cond.Use[vtFloat])
		{
			unsigned int newValue = BytesToDword(cur), oldValue = BytesToDword(was);
			Swap32(&newValue);
			Swap32(&oldValue);
			const float newFloat = BitsToFloat(newValue), oldFloat = BitsToFloat(oldValue);
			if (CompareFloat(&Cond, oldFloat, newFloat))
			{
				Count[vtFloat]++;
				out.Add(vtFloat, addr, &newValue, 4);
				if (Count[vtFloat] <= limit)
					FloatResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %f >> %f", Count[vtFloat], addr, (double)oldFloat, (double)newFloat));
			}
		}
		if (Cond.Use[vtDouble])
		{
			init->Read(&dwas[4], 4);
			now->Read(&dcur[4], 4);
			init->Position = init->Position - 4;
			now->Position = now->Position - 4;
			memcpy(dcur, cur, 4);
			memcpy(dwas, was, 4);
			Swap64(dcur);
			Swap64(dwas);
			const double newDouble = BytesToDouble(dcur), oldDouble = BytesToDouble(dwas);
			if (CompareDouble(&Cond, oldDouble, newDouble))
			{
				Count[vtDouble]++;
				out.Add(vtDouble, addr, dcur, 8);
				if (Count[vtDouble] <= limit)
					DoubleResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %f >> %f", Count[vtDouble], addr, oldDouble, newDouble));
			}
		}

		step += 4;
		if (step >= 0x10000)
		{
			ProgressBar->Position = ProgressBar->Position + 1;
			step = 0;
		}
	}
	out.Finish();
	delete init;
	delete now;
	Cond.Pass++;
	StatusLabel->Caption = L"OK";
}
//---------------------------------------------------------------------------
// Later passes: re-read every hit of the last pass from the console and keep the ones that pass. The last
// pass's part files (S01_<pass-1>.<part>) are loaded one at a time and deleted.
void TSearch2Form::SearchNext()
{
	TMemoryStream *in = new TMemoryStream;
	StatusLabel->Caption = L"Searching...";
	SetCurrentDir(StartDir);
	ClearMemos();
	unsigned char inPart = 0;
	const unsigned int limit = (unsigned int)DisplayEdit->Text.ToInt();
	UnicodeString inName = UnicodeString().sprintf(L"S01_%02d.%02d", Cond.Pass - 1, inPart);
	TResultFile out(Cond.Pass);
	ProgressBar->Max = (int)(Count[vt8] + Count[vt16] + Count[vt32] + Count[vtFloat] + Count[vtDouble]);
	ProgressBar->Position = 0;
	const unsigned int stepSize = (unsigned int)ProgressBar->Max / 0x2000;
	memset(Count, 0, sizeof Count);
	if (FileExists(inName))
	{
		CacheBuf = new unsigned char[0x10000];
		CacheStart = 0;
		CacheEnd = 0;
		in->LoadFromFile(inName);
		DeleteFile(inName);
		unsigned int step = 0;
		for (unsigned int i = 0; i < (unsigned int)ProgressBar->Max && SearchState == 2; i++)
		{
			Application->ProcessMessages();
			out.CheckFull();
			if (in->Position == in->Size)
			{
				// Next part of the last pass. Position is reset first: LoadFromFile keeps it.
				in->Position = 0;
				inPart++;
				inName = UnicodeString().sprintf(L"S01_%02d.%02d", Cond.Pass - 1, inPart);
				in->LoadFromFile(inName);
				DeleteFile(inName);
			}
			unsigned char type = 0;
			unsigned int addr = 0;
			in->Read(&type, 1);
			in->Read(&addr, 4);
			switch (type)
			{
			case vt8:
			{
				unsigned char was = 0, now = 0;
				in->Read(&was, 1);
				if (!Cond.Use[vt8])
					break;
				CachedRead(addr, &now, 1);
				if (CompareInt(&Cond, vt8, was, now))
				{
					Count[vt8]++;
					out.Add(vt8, addr, &now, 1);
					if (Count[vt8] <= limit)
					{
						if (HexCheck->Checked)
							OneByteResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %02X >> %02X", Count[vt8], addr, was, now));
						else
							OneByteResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %u >> %u", Count[vt8], addr, was, now));
					}
				}
				break;
			}
			case vt16:
			{
				unsigned short was = 0, now = 0;
				in->Read(&was, 2);
				if (!Cond.Use[vt16])
					break;
				CachedRead(addr, &now, 2);
				Swap16(&now);
				if (CompareInt(&Cond, vt16, was, now))
				{
					Count[vt16]++;
					out.Add(vt16, addr, &now, 2);
					if (Count[vt16] <= limit)
					{
						if (HexCheck->Checked)
							TwoBytesResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %04X >> %04X", Count[vt16], addr, was, now));
						else
							TwoBytesResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %u >> %u", Count[vt16], addr, was, now));
					}
				}
				break;
			}
			case vt32:
			{
				unsigned int was = 0, now = 0;
				in->Read(&was, 4);
				if (!Cond.Use[vt32])
					break;
				CachedRead(addr, &now, 4);
				Swap32(&now);
				if (CompareInt(&Cond, vt32, was, now))
				{
					Count[vt32]++;
					out.Add(vt32, addr, &now, 4);
					if (Count[vt32] <= limit)
					{
						if (HexCheck->Checked)
							FourBytesResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %08X >> %08X", Count[vt32], addr, was, now));
						else
							FourBytesResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %u >> %u", Count[vt32], addr, was, now));
					}
				}
				break;
			}
			case vtFloat:
			{
				unsigned int was = 0, now = 0;
				in->Read(&was, 4);
				if (!Cond.Use[vtFloat])
					break;
				CachedRead(addr, &now, 4);
				Swap32(&now);
				const float oldFloat = BitsToFloat(was), newFloat = BitsToFloat(now);
				if (CompareFloat(&Cond, oldFloat, newFloat))
				{
					Count[vtFloat]++;
					out.Add(vtFloat, addr, &now, 4);
					if (Count[vtFloat] <= limit)
						FloatResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %f >> %f", Count[vtFloat], addr, (double)oldFloat, (double)newFloat));
				}
				break;
			}
			case vtDouble:
			{
				unsigned char was[8], now[8];
				in->Read(was, 8);
				if (!Cond.Use[vtDouble])
					break;
				CachedRead(addr, now, 4);
				CachedRead(addr + 4, now + 4, 4);
				Swap64(now);
				const double oldDouble = BytesToDouble(was), newDouble = BytesToDouble(now);
				if (CompareDouble(&Cond, oldDouble, newDouble))
				{
					Count[vtDouble]++;
					out.Add(vtDouble, addr, now, 8);
					if (Count[vtDouble] <= limit)
						DoubleResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %f >> %f", Count[vtDouble], addr, oldDouble, newDouble));
				}
				break;
			}
			default:
				break;
			}
			if (++step >= stepSize)
			{
				ProgressBar->Position = ProgressBar->Position + (int)step;
				step = 0;
			}
		}
		out.Finish();
		delete[] CacheBuf;
		CacheBuf = NULL;
		Cond.Pass++;
	}
	delete in;
	StatusLabel->Caption = L"OK";
}
//---------------------------------------------------------------------------
// Same as Init: like SearchNext, but the old value of each hit comes from the Init dump (S01.bin) instead of the
// last pass, so it finds values that are back to what they were at Init.
void TSearch2Form::SearchSameAsInit()
{
	TMemoryStream *in = new TMemoryStream;
	TMemoryStream *init = new TMemoryStream;
	StatusLabel->Caption = L"Searching...";
	SetCurrentDir(StartDir);
	ClearMemos();
	unsigned char inPart = 0;
	const unsigned int limit = (unsigned int)DisplayEdit->Text.ToInt();
	UnicodeString inName = UnicodeString().sprintf(L"S01_%02d.%02d", Cond.Pass - 1, inPart);
	TResultFile out(Cond.Pass);
	ProgressBar->Max = (int)(Count[vt8] + Count[vt16] + Count[vt32] + Count[vtFloat] + Count[vtDouble]);
	ProgressBar->Position = 0;
	const unsigned int stepSize = (unsigned int)ProgressBar->Max / 0x2000;
	memset(Count, 0, sizeof Count);
	if (FileExists(inName))
	{
		init->LoadFromFile(L"S01.bin");
		CacheBuf = new unsigned char[0x10000];
		CacheStart = 0;
		CacheEnd = 0;
		in->LoadFromFile(inName);
		DeleteFile(inName);
		unsigned int step = 0;
		for (unsigned int i = 0; i < (unsigned int)ProgressBar->Max && SearchState == 2; i++)
		{
			Application->ProcessMessages();
			out.CheckFull();
			if (in->Position == in->Size)
			{
				in->Position = 0;
				inPart++;
				inName = UnicodeString().sprintf(L"S01_%02d.%02d", Cond.Pass - 1, inPart);
				in->LoadFromFile(inName);
				DeleteFile(inName);
			}
			unsigned char type = 0;
			unsigned int addr = 0;
			in->Read(&type, 1);
			in->Read(&addr, 4);
			init->Position = addr - Cond.Start;
			switch (type)
			{
			case vt8:
			{
				unsigned char was = 0, now = 0;
				in->Position = in->Position + 1;	// the last pass's value is not used
				init->Read(&was, 1);
				if (!Cond.Use[vt8])
					break;
				CachedRead(addr, &now, 1);
				if (CompareInt(&Cond, vt8, was, now))
				{
					Count[vt8]++;
					out.Add(vt8, addr, &now, 1);
					if (Count[vt8] <= limit)
					{
						if (HexCheck->Checked)
							OneByteResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %02X >> %02X", Count[vt8], addr, was, now));
						else
							OneByteResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %u >> %u", Count[vt8], addr, was, now));
					}
				}
				break;
			}
			case vt16:
			{
				unsigned short was = 0, now = 0;
				in->Position = in->Position + 2;
				init->Read(&was, 2);
				if (!Cond.Use[vt16])
					break;
				CachedRead(addr, &now, 2);
				Swap16(&was);
				Swap16(&now);
				if (CompareInt(&Cond, vt16, was, now))
				{
					Count[vt16]++;
					out.Add(vt16, addr, &now, 2);
					if (Count[vt16] <= limit)
					{
						if (HexCheck->Checked)
							TwoBytesResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %04X >> %04X", Count[vt16], addr, was, now));
						else
							TwoBytesResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %u >> %u", Count[vt16], addr, was, now));
					}
				}
				break;
			}
			case vt32:
			{
				unsigned int was = 0, now = 0;
				in->Position = in->Position + 4;
				init->Read(&was, 4);
				if (!Cond.Use[vt32])
					break;
				CachedRead(addr, &now, 4);
				Swap32(&was);
				Swap32(&now);
				if (CompareInt(&Cond, vt32, was, now))
				{
					Count[vt32]++;
					out.Add(vt32, addr, &now, 4);
					if (Count[vt32] <= limit)
					{
						if (HexCheck->Checked)
							FourBytesResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %08X >> %08X", Count[vt32], addr, was, now));
						else
							FourBytesResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %u >> %u", Count[vt32], addr, was, now));
					}
				}
				break;
			}
			case vtFloat:
			{
				unsigned int was = 0, now = 0;
				in->Position = in->Position + 4;
				init->Read(&was, 4);
				if (!Cond.Use[vtFloat])
					break;
				CachedRead(addr, &now, 4);
				Swap32(&was);
				Swap32(&now);
				const float oldFloat = BitsToFloat(was), newFloat = BitsToFloat(now);
				if (CompareFloat(&Cond, oldFloat, newFloat))
				{
					Count[vtFloat]++;
					out.Add(vtFloat, addr, &now, 4);
					if (Count[vtFloat] <= limit)
						FloatResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %f >> %f", Count[vtFloat], addr, (double)oldFloat, (double)newFloat));
				}
				break;
			}
			case vtDouble:
			{
				unsigned char was[8], now[8];
				in->Position = in->Position + 8;
				init->Read(was, 8);
				if (!Cond.Use[vtDouble])
					break;
				CachedRead(addr, now, 4);
				CachedRead(addr + 4, now + 4, 4);
				Swap64(was);
				Swap64(now);
				const double oldDouble = BytesToDouble(was), newDouble = BytesToDouble(now);
				if (CompareDouble(&Cond, oldDouble, newDouble))
				{
					Count[vtDouble]++;
					out.Add(vtDouble, addr, now, 8);
					if (Count[vtDouble] <= limit)
						DoubleResultsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X : %f >> %f", Count[vtDouble], addr, oldDouble, newDouble));
				}
				break;
			}
			default:
				break;
			}
			if (++step >= stepSize)
			{
				ProgressBar->Position = ProgressBar->Position + (int)step;
				step = 0;
			}
		}
		out.Finish();
		delete[] CacheBuf;
		CacheBuf = NULL;
		Cond.Pass++;
	}
	delete in;
	delete init;
	StatusLabel->Caption = L"OK";
}
//---------------------------------------------------------------------------
