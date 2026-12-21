//---------------------------------------------------------------------------
#include <vcl.h>
#pragma hdrstop
USERES("met2edit.res");
USEFORM("met2.cpp", EditForm);
//---------------------------------------------------------------------------
WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    try
    {
        Application->Initialize();
        Application->CreateForm(__classid(TEditForm), &EditForm);
        Application->Run();
    }
    catch (Exception &exception)
    {
        Application->ShowException(&exception);
    }
    return 0;
}
//---------------------------------------------------------------------------
