//---------------------------------------------------------------------------
#include <vcl.h>
#pragma hdrstop
#include <tchar.h>
//---------------------------------------------------------------------------
USEFORM("Main.cpp", MainForm);
USEFORM("Memory.cpp", MemoryForm);
USEFORM("Allocate.cpp", AllocateForm);
USEFORM("Search.cpp", SearchForm);
USEFORM("Search2.cpp", Search2Form);
USEFORM("Break.cpp", BreakForm);
//---------------------------------------------------------------------------
// The main form shows the other five forms' group boxes as pages, so all six are created at start-up, in the
// original's order.
int WINAPI _tWinMain(HINSTANCE, HINSTANCE, LPTSTR, int)
{
	try
	{
		Application->Initialize();
		Application->CreateForm(__classid(TMainForm), &MainForm);
		Application->CreateForm(__classid(TMemoryForm), &MemoryForm);
		Application->CreateForm(__classid(TAllocateForm), &AllocateForm);
		Application->CreateForm(__classid(TSearchForm), &SearchForm);
		Application->CreateForm(__classid(TSearch2Form), &Search2Form);
		Application->CreateForm(__classid(TBreakForm), &BreakForm);
		Application->Run();
	}
	catch (Exception &exception)
	{
		Application->ShowException(&exception);
	}
	catch (...)
	{
		try
		{
			throw Exception("");
		}
		catch (Exception &exception)
		{
			Application->ShowException(&exception);
		}
	}
	return 0;
}
//---------------------------------------------------------------------------
