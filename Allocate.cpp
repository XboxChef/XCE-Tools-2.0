//---------------------------------------------------------------------------
#include <vcl.h>
#include <string.h>
#pragma hdrstop

#include "Allocate.h"
#include "Xbdm.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"
TAllocateForm *AllocateForm;
//---------------------------------------------------------------------------
__fastcall TAllocateForm::TAllocateForm(TComponent* Owner)
	: TForm(Owner)
{
}
//---------------------------------------------------------------------------
// Scan: list every committed memory region as "index : start - end".
void __fastcall TAllocateForm::ScanButtonClick(TObject *Sender)
{
	void *walk = NULL;
	DM_MEMORY_REGION region;
	RegionsMemo->Lines->Clear();
	// The original prints the index as a 16-bit unsigned value.
	unsigned short n = 0;
	while (pDmWalkCommittedMemory(&walk, &region) != XBDM_ENDOFLIST)
	{
		const unsigned int start = (unsigned int)region.BaseAddress;
		RegionsMemo->Lines->Add(UnicodeString().sprintf(L"%03d : %08X - %08X", n, start, start + region.Size));
		n++;
	}
	pDmCloseCommittedMemory(walk);
}
//---------------------------------------------------------------------------
// Dump: save console memory from start (DumpStartEdit) up to end (DumpEndEdit, not included) to the chosen file. Reads go
// in 16 MB chunks inside 0xC0000000-0xDFFFFFFF and 64 KB chunks elsewhere; a failed read writes zeros.
void __fastcall TAllocateForm::DumpButtonClick(TObject *Sender)
{
	if (!SaveDialog->Execute())
		return;

	StatusLabel->Caption = L"Dumping...";
	StatusLabel->Refresh();

	unsigned int addr = (unsigned int)(L"0x" + DumpStartEdit->Text).ToInt();
	const unsigned int chunk = (addr >= 0xC0000000 && addr < 0xE0000000) ? 0x1000000 : 0x10000;
	unsigned char *buf = new unsigned char[chunk];
	unsigned int left = (unsigned int)(L"0x" + DumpEndEdit->Text).ToInt() - addr;

	TFileStream *file = new TFileStream(SaveDialog->FileName, fmCreate);
	ProgressBar->Max = (left + chunk - 1) / chunk;
	ProgressBar->Position = 0;
	while (left != 0)
	{
		const unsigned int n = (left <= chunk) ? left : chunk;
		if (pDmGetMemory((const void *)addr, n, buf, NULL) < 0)
			memset(buf, 0, n);
		file->Write(buf, (int)n);
		addr += n;
		left -= n;
		ProgressBar->Position = ProgressBar->Position + 1;
	}
	delete file;
	delete[] buf;

	StatusLabel->Caption = L"OK";
}
//---------------------------------------------------------------------------
