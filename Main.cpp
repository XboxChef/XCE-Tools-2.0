//---------------------------------------------------------------------------
#include <vcl.h>
#include <math.h>
#include <string.h>
#pragma hdrstop

#include "Main.h"
#include "Xbdm.h"
#include "Memory.h"
#include "Allocate.h"
#include "Search.h"
#include "Search2.h"
#include "Break.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"
TMainForm *MainForm;

//---------------------------------------------------------------------------
// Shared state (declared in Xbdm.h)
HMODULE hXbdm = NULL;
PFN_DmSetMemory pDmSetMemory = NULL;
PFN_DmGetMemory pDmGetMemory = NULL;
PFN_DmStop pDmStop = NULL;
PFN_DmGo pDmGo = NULL;
PFN_DmWalkCommittedMemory pDmWalkCommittedMemory = NULL;
PFN_DmCloseCommittedMemory pDmCloseCommittedMemory = NULL;
PFN_DmSetDataBreakpoint pDmSetDataBreakpoint = NULL;
PFN_DmIsBreakpoint pDmIsBreakpoint = NULL;

UnicodeString StartDir;

unsigned int CacheStart = 0;
unsigned int CacheEnd = 0;
unsigned char *CacheBuf = NULL;

// Set by the Search page's "XBOX" box when a search starts: the original Xbox is little-endian like the PC, so
// no swap is needed; the Xbox 360 is big-endian, so values are swapped.
bool NoByteSwap = false;

//---------------------------------------------------------------------------
void Swap64(void *p)
{
	if (NoByteSwap)
		return;
	unsigned char *b = (unsigned char *)p;
	unsigned char t;
	t = b[0]; b[0] = b[7]; b[7] = t;
	t = b[1]; b[1] = b[6]; b[6] = t;
	t = b[2]; b[2] = b[5]; b[5] = t;
	t = b[3]; b[3] = b[4]; b[4] = t;
}
//---------------------------------------------------------------------------
void Swap32(void *p)
{
	if (NoByteSwap)
		return;
	unsigned char *b = (unsigned char *)p;
	unsigned char t;
	t = b[0]; b[0] = b[3]; b[3] = t;
	t = b[1]; b[1] = b[2]; b[2] = t;
}
//---------------------------------------------------------------------------
void Swap16(void *p)
{
	if (NoByteSwap)
		return;
	unsigned char *b = (unsigned char *)p;
	unsigned char t = b[0];
	b[0] = b[1];
	b[1] = t;
}
//---------------------------------------------------------------------------
void CachedRead(unsigned int addr, void *dst, unsigned char n)
{
	// Same test as the original: an address equal to CacheEnd still counts as inside the window.
	if (addr < CacheStart || addr > CacheEnd)
	{
		CacheStart = addr & 0xFFFF0000;
		CacheEnd = CacheStart + 0x10000;
		if (pDmGetMemory((const void *)CacheStart, 0x10000, CacheBuf, NULL) < 0)
			memset(CacheBuf, 0, 0x10000);
	}
	memcpy(dst, CacheBuf + (addr - CacheStart), n);
}
//---------------------------------------------------------------------------
bool CompareInt(const TSearchCond *c, unsigned char size, unsigned int oldValue, unsigned int newValue)
{
	const unsigned int value1 = c->Value1[size];
	switch (c->Mode)
	{
	case smExact:       return newValue == value1;
	case smChanged:     return newValue != oldValue;
	case smUnchanged:   return newValue == oldValue;
	case smIncreased:   return newValue > oldValue;
	case smDecreased:   return newValue < oldValue;
	case smIncreasedBy: return oldValue + value1 == newValue;
	case smDecreasedBy: return oldValue - value1 == newValue;
	case smBetween:     return value1 <= newValue && newValue <= c->Value2[size];
	case smChangedBy:   return oldValue + value1 == newValue || newValue == oldValue - value1;
	}
	return false;
}
//---------------------------------------------------------------------------
static unsigned int FloatBits(float f)
{
	unsigned int u;
	memcpy(&u, &f, sizeof u);
	return u;
}

static float BitsFloat(unsigned int u)
{
	float f;
	memcpy(&f, &u, sizeof f);
	return f;
}

static unsigned __int64 DoubleBits(double d)
{
	unsigned __int64 u;
	memcpy(&u, &d, sizeof u);
	return u;
}

// True when |d| >= 2^32, or d is infinite or NaN (the original tests the exponent bits).
static bool DoubleOutOfRange(double d)
{
	return (unsigned int)((DoubleBits(d) >> 32) & 0x7FFFFFFF) >= 0x41F00000;
}
//---------------------------------------------------------------------------
bool CompareFloat(const TSearchCond *c, float oldValue, float newValue)
{
	// Ordered tests skip values that are too large to be meaningful (|x| >= 2^32). For smBetween only the
	// new value is checked.
	if (c->Mode >= smIncreased)
	{
		if (fabs(newValue) >= 4294967296.0)
			return false;
		if (c->Mode != smBetween && fabs(oldValue) >= 4294967296.0)
			return false;
	}
	const float value1 = BitsFloat(c->Value1[3]);
	switch (c->Mode)
	{
	case smExact:       return FloatBits(newValue) == c->Value1[3];
	case smChanged:     return FloatBits(newValue) != FloatBits(oldValue);
	case smUnchanged:   return FloatBits(newValue) == FloatBits(oldValue);
	case smIncreased:   return newValue > oldValue;
	case smDecreased:   return newValue < oldValue;
	case smIncreasedBy: return oldValue + value1 == newValue;
	case smDecreasedBy: return oldValue - value1 == newValue;
	case smBetween:     return newValue >= value1 && newValue <= BitsFloat(c->Value2[3]);
	case smChangedBy:   return oldValue + value1 == newValue || oldValue - value1 == newValue;
	}
	return false;
}
//---------------------------------------------------------------------------
bool CompareDouble(const TSearchCond *c, double oldValue, double newValue)
{
	if (c->Mode >= smIncreased)
	{
		if (DoubleOutOfRange(newValue))
			return false;
		if (c->Mode != smBetween && DoubleOutOfRange(oldValue))
			return false;
	}
	const double value1 = c->DValue1;
	switch (c->Mode)
	{
	case smExact:       return DoubleBits(newValue) == DoubleBits(c->DValue1);
	case smChanged:     return DoubleBits(newValue) != DoubleBits(oldValue);
	case smUnchanged:   return DoubleBits(newValue) == DoubleBits(oldValue);
	case smIncreased:   return newValue > oldValue;
	case smDecreased:   return newValue < oldValue;
	case smIncreasedBy: return oldValue + value1 == newValue;
	case smDecreasedBy: return oldValue - value1 == newValue;
	case smBetween:     return newValue >= value1 && newValue <= c->DValue2;
	case smChangedBy:   return oldValue + value1 == newValue || oldValue - value1 == newValue;
	}
	return false;
}

//---------------------------------------------------------------------------
__fastcall TMainForm::TMainForm(TComponent* Owner)
	: TForm(Owner)
{
}
//---------------------------------------------------------------------------
void __fastcall TMainForm::FormCreate(TObject *Sender)
{
	hXbdm = LoadLibraryA("xbdm.dll");
	if (hXbdm != NULL)
	{
		pDmSetMemory = (PFN_DmSetMemory)GetProcAddress(hXbdm, "DmSetMemory");
		pDmGetMemory = (PFN_DmGetMemory)GetProcAddress(hXbdm, "DmGetMemory");
		pDmStop = (PFN_DmStop)GetProcAddress(hXbdm, "DmStop");
		pDmGo = (PFN_DmGo)GetProcAddress(hXbdm, "DmGo");
		pDmWalkCommittedMemory = (PFN_DmWalkCommittedMemory)GetProcAddress(hXbdm, "DmWalkCommittedMemory");
		pDmCloseCommittedMemory = (PFN_DmCloseCommittedMemory)GetProcAddress(hXbdm, "DmCloseCommittedMemory");
		pDmSetDataBreakpoint = (PFN_DmSetDataBreakpoint)GetProcAddress(hXbdm, "DmSetDataBreakpoint");
		pDmIsBreakpoint = (PFN_DmIsBreakpoint)GetProcAddress(hXbdm, "DmIsBreakpoint");
		StartDir = GetCurrentDir();
	}
	else
	{
		ShowMessage("xbdm.dll not found!!!");
	}
}
//---------------------------------------------------------------------------
void __fastcall TMainForm::FormClose(TObject *Sender, TCloseAction &Action)
{
	if (hXbdm != NULL)
		FreeLibrary(hXbdm);
}
//---------------------------------------------------------------------------
void __fastcall TMainForm::FormShow(TObject *Sender)
{
	SearchForm->PageGroup->Parent = this;
}
//---------------------------------------------------------------------------
// Page switching: move the chosen page into this window and send the others back to their own forms.
void __fastcall TMainForm::Search1ItemClick(TObject *Sender)
{
	SearchForm->PageGroup->Parent = this;
	AllocateForm->PageGroup->Parent = AllocateForm;
	MemoryForm->PageGroup->Parent = MemoryForm;
	Search2Form->PageGroup->Parent = Search2Form;
	BreakForm->PageGroup->Parent = BreakForm;
}
//---------------------------------------------------------------------------
void __fastcall TMainForm::Search2ItemClick(TObject *Sender)
{
	Search2Form->PageGroup->Parent = this;
	MemoryForm->PageGroup->Parent = MemoryForm;
	SearchForm->PageGroup->Parent = SearchForm;
	AllocateForm->PageGroup->Parent = AllocateForm;
	BreakForm->PageGroup->Parent = BreakForm;
}
//---------------------------------------------------------------------------
void __fastcall TMainForm::MemoryItemClick(TObject *Sender)
{
	MemoryForm->PageGroup->Parent = this;
	AllocateForm->PageGroup->Parent = AllocateForm;
	SearchForm->PageGroup->Parent = SearchForm;
	Search2Form->PageGroup->Parent = Search2Form;
	BreakForm->PageGroup->Parent = BreakForm;
}
//---------------------------------------------------------------------------
void __fastcall TMainForm::AllocateItemClick(TObject *Sender)
{
	AllocateForm->PageGroup->Parent = this;
	MemoryForm->PageGroup->Parent = MemoryForm;
	SearchForm->PageGroup->Parent = SearchForm;
	Search2Form->PageGroup->Parent = Search2Form;
	BreakForm->PageGroup->Parent = BreakForm;
}
//---------------------------------------------------------------------------
void __fastcall TMainForm::BreakPointItemClick(TObject *Sender)
{
	BreakForm->PageGroup->Parent = this;
	Search2Form->PageGroup->Parent = Search2Form;
	MemoryForm->PageGroup->Parent = MemoryForm;
	SearchForm->PageGroup->Parent = SearchForm;
	AllocateForm->PageGroup->Parent = AllocateForm;
}
//---------------------------------------------------------------------------
// Stop / Go the console. The original compares the caption with "S&top" (C++Builder 6 menus add the
// accelerator at run time); StripHotkey makes the test work whether or not the '&' has been added.
void __fastcall TMainForm::StopItemClick(TObject *Sender)
{
	if (StripHotkey(StopItem->Caption) == L"Stop")
	{
		pDmStop();
		StopItem->Caption = L"G&o";
	}
	else
	{
		pDmGo();
		StopItem->Caption = L"S&top";
	}
}
//---------------------------------------------------------------------------
