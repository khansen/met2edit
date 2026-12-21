//---------------------------------------------------------------------------
#include <vcl.h>
#pragma hdrstop

#include <stdlib.h>
#include "m2class.h"
#include "met2.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"
TEditForm *EditForm;
//---------------------------------------------------------------------------
__fastcall TEditForm::TEditForm(TComponent* Owner)
    : TForm(Owner)
{
}
//---------------------------------------------------------------------------
void __fastcall TEditForm::Open1Click(TObject *Sender)
{
if (OpenDialog1->Execute() == true)
    {
    TMet2View *viewer = new TMet2View(EditForm);
    try
        {
        viewer->LoadFromFile(OpenDialog1->FileName.c_str());
        }
    catch (...)
        {
        delete viewer;
        throw;
        }
    delete Met2Viewer;
    Met2Viewer = viewer;
    Met2Viewer->DrawRoom();
    }
}
//---------------------------------------------------------------------------

void __fastcall TEditForm::FormPaint(TObject *Sender)
{
if (Met2Viewer)
    Met2Viewer->Paint();
}
//---------------------------------------------------------------------------

void __fastcall TEditForm::FormCreate(TObject *Sender)
{
Met2Viewer = NULL;
Open1Click(Sender);
}
//---------------------------------------------------------------------------


void __fastcall TEditForm::FormKeyDown(TObject *Sender, WORD &Key,
      TShiftState Shift)
{
if (!Met2Viewer)
    return;
switch (Key)
    {
    case 37:    // Left
    if (Met2Viewer->MapPosX != 0)
        {
        Met2Viewer->MapPosX--;
        Met2Viewer->DrawRoom();
        }
    break;

    case 38:    // Up
    if (Met2Viewer->MapPosY != 0)
        {
        Met2Viewer->MapPosY--;
        Met2Viewer->DrawRoom();
        }
    break;

    case 39:    // Right
    if (Met2Viewer->MapPosX != 15)
        {
        Met2Viewer->MapPosX++;
        Met2Viewer->DrawRoom();
        }
    break;

    case 40:    // Down
    if (Met2Viewer->MapPosY != 15)
        {
        Met2Viewer->MapPosY++;
        Met2Viewer->DrawRoom();
        }
    break;
    }
}
//---------------------------------------------------------------------------

void __fastcall TEditForm::Save1Click(TObject *Sender)
{
if (!Met2Viewer)
    return;
TSaveDialog *dialog = new TSaveDialog(this);
try
    {
    dialog->DefaultExt = "gb";
    dialog->Options = dialog->Options << ofOverwritePrompt;
    if (dialog->Execute())
        Met2Viewer->SaveToFile(dialog->FileName.c_str());
    }
__finally
    {
    delete dialog;
    }
}
//---------------------------------------------------------------------------

void __fastcall TEditForm::FormClose(TObject *Sender, TCloseAction &Action)
{
delete Met2Viewer;
Met2Viewer = NULL;
}
//---------------------------------------------------------------------------

void __fastcall TEditForm::Exit1Click(TObject *Sender)
{
Application->Terminate();    
}
//---------------------------------------------------------------------------

