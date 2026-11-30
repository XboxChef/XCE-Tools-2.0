//---------------------------------------------------------------------------
// Shared state for all pages: the xbdm.dll entry points, the 64 KB console-memory read cache and the helpers
// the search pages use. Defined in Main.cpp (the original kept them in the Main unit).
//---------------------------------------------------------------------------
#ifndef XbdmH
#define XbdmH
//---------------------------------------------------------------------------
#include <windows.h>
#include <System.hpp>
//---------------------------------------------------------------------------
// xbdm.dll is the Xbox 360 SDK's debug-manager library (prototypes as in the SDK's include/win32/xbdm.h).
// It is loaded at run time by TMainForm::FormCreate, so the project builds without the SDK installed.
// The DLL is 32-bit: build this project for the Win32 platform.
struct DM_MEMORY_REGION
{
	void *BaseAddress;
	DWORD Size;
	DWORD Protect;
};

// Returned by the DmWalk* functions after the last item.
#define XBDM_ENDOFLIST ((HRESULT)0x82DA0104)

// Data breakpoint types (DmSetDataBreakpoint / DmIsBreakpoint).
#define DMBREAK_NONE      0
#define DMBREAK_WRITE     1
#define DMBREAK_READWRITE 2
#define DMBREAK_EXECUTE   3
#define DMBREAK_FIXED     4
#define DMBREAK_READ      5

typedef HRESULT (__stdcall *PFN_DmSetMemory)(void *lpbAddr, DWORD cb, const void *lpbBuf, DWORD *pcbRet);
typedef HRESULT (__stdcall *PFN_DmGetMemory)(const void *lpbAddr, DWORD cb, void *lpbBuf, DWORD *pcbRet);
typedef HRESULT (__stdcall *PFN_DmStop)(void);
typedef HRESULT (__stdcall *PFN_DmGo)(void);
typedef HRESULT (__stdcall *PFN_DmWalkCommittedMemory)(void **ppWalk, DM_MEMORY_REGION *pdmr);
typedef HRESULT (__stdcall *PFN_DmCloseCommittedMemory)(void *pWalk);
typedef HRESULT (__stdcall *PFN_DmSetDataBreakpoint)(void *addr, DWORD dwType, DWORD dwSize);
typedef HRESULT (__stdcall *PFN_DmIsBreakpoint)(void *addr, DWORD *dwType);

extern HMODULE hXbdm;
extern PFN_DmSetMemory pDmSetMemory;
extern PFN_DmGetMemory pDmGetMemory;
extern PFN_DmStop pDmStop;
extern PFN_DmGo pDmGo;
extern PFN_DmWalkCommittedMemory pDmWalkCommittedMemory;
extern PFN_DmCloseCommittedMemory pDmCloseCommittedMemory;
extern PFN_DmSetDataBreakpoint pDmSetDataBreakpoint;
extern PFN_DmIsBreakpoint pDmIsBreakpoint;

// Folder the program started in. The search pages switch back to it before they write their result files.
extern UnicodeString StartDir;

//---------------------------------------------------------------------------
// Read cache: one 64 KB-aligned window of console memory. CacheBuf (0x10000 bytes) is allocated by the
// search pages before their first scan.
extern unsigned int CacheStart;
extern unsigned int CacheEnd;
extern unsigned char *CacheBuf;

// True when the Search page's "XBOX" box was ticked at search start (original Xbox, little-endian): Swap64/32/16
// then leave values as they are.
extern bool NoByteSwap;

// Copies n bytes at console address addr into dst, refilling the window when addr falls outside it.
void CachedRead(unsigned int addr, void *dst, unsigned char n);

// Console memory is big-endian. These reverse a value in place (they do nothing on a big-endian host).
void Swap64(void *p);
void Swap32(void *p);
void Swap16(void *p);

//---------------------------------------------------------------------------
// One search condition, as the search pages fill it in. The layout matches the original (offsets in the
// comments); the compare helpers read Mode, Value1/Value2 and DValue1/DValue2.
enum TSearchMode
{
	smExact = 0,     // new == Value1
	smChanged,       // new != old
	smUnchanged,     // new == old
	smIncreased,     // new > old
	smDecreased,     // new < old
	smIncreasedBy,   // new == old + Value1
	smDecreasedBy,   // new == old - Value1
	smBetween,       // Value1 <= new <= Value2
	smChangedBy      // new == old + Value1 or new == old - Value1
};

// Value types, in the order of TSearchCond::Use and of the type byte in the result files.
enum TValueType { vt8 = 0, vt16, vt32, vtFloat, vtDouble };

#pragma pack(push, 1)
struct TSearchCond
{
	unsigned char Pass;         // +0  searches done since Init: 0 = the next one is the first; part of the file names
	unsigned char Mode;         // +1  TSearchMode
	unsigned int Start;         // +2  address range set by Init
	unsigned int End;           // +6
	unsigned char Use[5];       // +10 which TValueType to search, from the type check boxes
	unsigned char Pad;          // +15
	unsigned int Value1[4];     // +16 by value size: [0] 8-bit, [1] 16-bit, [2] 32-bit, [3] float bits
	unsigned int Value2[4];     // +32 upper bound for smBetween, same indexing
	double DValue1;             // +48 double searches
	double DValue2;             // +56
};
#pragma pack(pop)

// Return true when newValue passes the condition. size indexes Value1/Value2 (0..2).
bool CompareInt(const TSearchCond *c, unsigned char size, unsigned int oldValue, unsigned int newValue);
bool CompareFloat(const TSearchCond *c, float oldValue, float newValue);
bool CompareDouble(const TSearchCond *c, double oldValue, double newValue);
//---------------------------------------------------------------------------
#endif
