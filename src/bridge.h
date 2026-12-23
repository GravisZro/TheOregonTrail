#pragma once

// Pascal-unit backends used by the translated game units.  These namespaces
// expose the Turbo Pascal procedure names (UUI.PascalText, Graph.Line,
// UImage.DrawImage, ...) over the host asset/render backend.  The game units are
// translated one-for-one from pascal/v2.0/*.PAS and call these directly.

#include "pascal.h"
#include "upcx_globals.h"

namespace uui
{
using namespace pascal;

int RandomInt(Word n);
void CenteredText(const string& S, int X, int Y);
void PascalText(int X, int Y, const string& S, int Color = 15);
void PascalTextXY(int X, int Y, const string& S, int Color = 15);
void ClearRegion(int X1, int Y1, int X2, int Y2);
void WaitSpace();
void GetKey(Char& Key);
string WrapText(int Width, const string& S);
void ReadChoice(int MinLen, int MaxLen, const string& Choices, string& Answer);
void InitializeProgram();
void ShutdownProgram();
void HideCursor();
void ShowLogo();
void DrawMainMenu();
void SetTextMode(int Mode);
void LossAnimation();
} // namespace uui


namespace graph
{
void ClearDevice();
void SetColor(int Color);
void SetFillStyle(int Style, int Color);
void Bar(int X1, int Y1, int X2, int Y2);
void FillPoly(int Count, const pascal::Integer* Points);
void PutPixel(int X, int Y, int Color);
void Line(int X1, int Y1, int X2, int Y2);
void LineTo(int X, int Y);
void MoveTo(int X, int Y);
void Rectangle(int X1, int Y1, int X2, int Y2);
} // namespace graph

namespace crt
{
using namespace pascal;

void GotoXY(int X, int Y);
bool KeyPressed();
Char ReadKey();
void Sound(int Freq);
void NoSound();
void Delay(int Ms);
void TextColor(int Color);
void ClrScr();
} // namespace crt

namespace umem
{
using namespace pascal;

void SetInterruptVector(int IntNo, Pointer Handler);
} // namespace umem

namespace usound
{
void Sound(int Freq);
void NoSound();
} // namespace usound
