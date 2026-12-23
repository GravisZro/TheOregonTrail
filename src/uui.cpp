#include "uui.h"
#include "uimage.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <string>
#include <vector>

#include "lib/asset_loader.h"
#include "lib/platform.h"
#include "lib/globals.h"
#include "lib/render.h"
#include "lib/save_format.h"

namespace uui
{

// ---------------------------------------------------------------------------
// Implementation-section state
// ---------------------------------------------------------------------------
namespace
{

int gTextForeground = 15;
int gTextBackground = 0;
int gPendingKey = 0;
bool gKeyBuffered = false;
bool gTextInputActive = false;
int gExtSecond = 0;
int gExitCode = 0;

// 0x10490:0x10D3 TimerISR
void TimerISR()
{
  TimerCounter = static_cast<LongInt>(TimerCounter + 1);
}

Word StrLen(const string& S)
{
  return Length(S);
}

int PosChar(Char C, const char* Set)
{
  return Pos(string(C), string(Set));
}

void ValInt(const string& S, Integer& Out, Integer& Code)
{
  int O = 0;
  int C = 0;
  Val(S, O, C);
  Out = static_cast<Integer>(O);
  Code = static_cast<Integer>(C);
}

Real RandomReal()
{
  return game.rngReal().toDouble();
}

// UFont.SetFontColors over the UFONT-compatible render state.
Word SetFontColors(Word A, Word B)
{
  gTextForeground = A;
  gTextBackground = B;
  render::fontSetColors(A, B);
  return 0;
}

// UImage primitives over the asset store.  bridge.h no longer exposes the
// uimage namespace, so the few UUI callers go through these local helpers.
const IndexedImage* ImageFromName(const string& Name)
{
  // The asset store accepts the original Pascal file name (e.g. "P16.PCC").
  return assets.image(Name.toStd());
}

void DrawImage(Pointer Image, const TFrameRect& Rect, int X, int Y)
{
  const IndexedImage* Img = static_cast<const IndexedImage*>(Image);
  if (!Img)
    return;
  render::drawSprite(Img, Rect.A, Rect.B, Rect.C, Rect.D, X, Y, false);
}

void LoadImage(const string& FileName, Pointer& Image)
{
  Image = const_cast<IndexedImage*>(ImageFromName(FileName));
}

void LoadAndShowImage(const string& FileName, int X, int Y)
{
  // Delegate to UImage so standalone resources such as LOGO.256 are handled.
  uimage::LoadAndShowImage(FileName, static_cast<Integer>(X), static_cast<Integer>(Y));
}

// The original ImageSize / GetImage / PutImage primitives.  The image is
// stored with a four-byte width/height header because the Pascal caller only
// keeps the total size in SavedImageSize.
Word ImageSize(Word X1, Word Y1, Word X2, Word Y2)
{
  return static_cast<Word>((X2 - X1 + 1) * (Y2 - Y1 + 1) + 4);
}

Pointer GetImageRegion(int X1, int Y1, int X2, int Y2, Word& Size)
{
  int W = X2 - X1 + 1;
  int H = Y2 - Y1 + 1;
  if (W <= 0 || H <= 0)
  {
    Size = 0;
    return nullptr;
  }
  Size = static_cast<Word>(W * H + 4);
  Byte* Img = static_cast<Byte*>(std::malloc(Size));
  if (!Img)
    return nullptr;
  Img[0] = static_cast<Byte>(W & 0xff);
  Img[1] = static_cast<Byte>((W >> 8) & 0xff);
  Img[2] = static_cast<Byte>(H & 0xff);
  Img[3] = static_cast<Byte>((H >> 8) & 0xff);
  for (int Y = 0; Y < H; ++Y)
  {
    if (render::cgaMode)
    {
      for (int X = 0; X < W; ++X)
        Img[4 + Y * W + X] = render::cgaFb[static_cast<size_t>(Y1 + Y) * 640 + (X1 + X)];
    }
    else
    {
      std::memcpy(Img + 4 + Y * W, render::fb + static_cast<size_t>(Y1 + Y) * SCR_W + X1, W);
    }
  }
  return Img;
}

void PutImageRegion(int X, int Y, Pointer Image)
{
  const Byte* Img = static_cast<const Byte*>(Image);
  if (!Img)
    return;
  int W = Img[0] | (Img[1] << 8);
  int H = Img[2] | (Img[3] << 8);
  for (int Row = 0; Row < H; ++Row)
  {
    if (render::cgaMode)
    {
      for (int Col = 0; Col < W; ++Col)
        render::cgaFb[static_cast<size_t>(Y + Row) * 640 + (X + Col)] = Img[4 + Row * W + Col];
    }
    else
    {
      std::memcpy(render::fb + static_cast<size_t>(Y + Row) * SCR_W + X, Img + 4 + Row * W, W);
    }
  }
}

// BGI PieSlice / FillPoly are not in bridge.h; these two helpers use the
// underlying render primitives (the translated DrawTombstone calls them with
// the same coordinates and colours as the Pascal source).
void FillPolyShape(int NumPoints, const Integer* Points, int Color);

void PieSliceShape(int X, int Y, int StartAngle, int EndAngle, int Radius,
                   int FillColor, int LineColor)
{
  if (EndAngle < StartAngle)
    return;

  std::vector<Integer> Points;
  Points.reserve(static_cast<size_t>(EndAngle - StartAngle + 3) * 2);
  Points.push_back(static_cast<Integer>(X));
  Points.push_back(static_cast<Integer>(Y));
  for (int A = StartAngle; A <= EndAngle; ++A)
  {
    double Rad = A * 3.14159265358979323846 / 180.0;
    Points.push_back(static_cast<Integer>(X + static_cast<int>(std::cos(Rad) * Radius)));
    Points.push_back(static_cast<Integer>(Y - static_cast<int>(std::sin(Rad) * Radius)));
  }

  const int NumPoints = static_cast<int>(Points.size() / 2);
  FillPolyShape(NumPoints, Points.data(), FillColor);

  // BGI draws the pie outline with the current line colour.
  render::line(X, Y, Points[2], Points[3], LineColor);
  render::line(X, Y, Points[Points.size() - 2], Points[Points.size() - 1], LineColor);
  for (int I = 2; I + 3 < (int)Points.size(); I += 2)
    render::line(Points[I], Points[I + 1], Points[I + 2], Points[I + 3], LineColor);
}

void FillPolyShape(int NumPoints, const Integer* Points, int Color)
{
  if (NumPoints < 3)
    return;
  int MinY = Points[1], MaxY = Points[1];
  for (int I = 0; I < NumPoints; ++I)
  {
    MinY = std::min(MinY, static_cast<int>(Points[I * 2 + 1]));
    MaxY = std::max(MaxY, static_cast<int>(Points[I * 2 + 1]));
  }
  for (int Y = MinY; Y <= MaxY; ++Y)
  {
    int Left = 0x7fff, Right = -0x7fff;
    for (int I = 0; I < NumPoints; ++I)
    {
      int J = (I + 1) % NumPoints;
      int Y1 = Points[I * 2 + 1];
      int Y2 = Points[J * 2 + 1];
      if ((Y1 <= Y && Y2 > Y) || (Y2 <= Y && Y1 > Y))
      {
        int X1 = Points[I * 2];
        int X2 = Points[J * 2];
        int X = X1 + (Y - Y1) * (X2 - X1) / (Y2 - Y1);
        Left = std::min(Left, X);
        Right = std::max(Right, X);
      }
    }
    if (Left <= Right)
      render::fillRect(Left, Y, Right - Left + 1, 1, Color);
  }
  for (int I = 0; I < NumPoints; ++I)
  {
    int J = (I + 1) % NumPoints;
    render::line(Points[I * 2], Points[I * 2 + 1],
                 Points[J * 2], Points[J * 2 + 1], Color);
  }
}

// Map a platform key code to the Turbo Pascal ReadKey sequence.  Extended keys
// return 0 first and leave the scan code for the next ReadKey call.
int MapPlatformKey(int K)
{
  if (K == platform::KeyEscape)
    return 27;
  if (K == platform::KeyReturn)
    return 13;
  if (K == platform::KeySpace)
    return 32;
  if (K == platform::KeyBackspace)
    return 8;
  if (K == platform::KeyTab)
    return 9;
  switch (K)
  {
    case platform::KeyKp0:
      return '0';
    case platform::KeyKp1:
      return '1';
    case platform::KeyKp2:
      return '2';
    case platform::KeyKp3:
      return '3';
    case platform::KeyKp4:
      return '4';
    case platform::KeyKp5:
      return '5';
    case platform::KeyKp6:
      return '6';
    case platform::KeyKp7:
      return '7';
    case platform::KeyKp8:
      return '8';
    case platform::KeyKp9:
      return '9';
    default:
      break;
  }
  switch (K)
  {
    case platform::KeyUp:
      gExtSecond = 0x48;
      return 0;
    case platform::KeyDown:
      gExtSecond = 0x50;
      return 0;
    case platform::KeyLeft:
      gExtSecond = 0x4B;
      return 0;
    case platform::KeyRight:
      gExtSecond = 0x4D;
      return 0;
    case platform::KeyHome:
      gExtSecond = 0x47;
      return 0;
    case platform::KeyEnd:
      gExtSecond = 0x4F;
      return 0;
    case platform::KeyPageUp:
      gExtSecond = 0x49;
      return 0;
    case platform::KeyPageDown:
      gExtSecond = 0x51;
      return 0;
    case platform::KeyInsert:
      gExtSecond = 0x52;
      return 0;
    case platform::KeyDelete:
      gExtSecond = 0x53;
      return 0;
    default:
      break;
  }
  return K & 0xff;
}

bool KeyPressedRaw()
{
  if (gKeyBuffered)
    return true;
  render::present();
  int K = render::pollKeyNonBlocking();
  if (K == 0)
  {
    if (render::quit)
      GameQuitFlag = true;
    return false;
  }
  gPendingKey = MapPlatformKey(K);
  gKeyBuffered = true;
  return true;
}

int ReadKeyRaw()
{
  if (gExtSecond != 0)
  {
    int C = gExtSecond;
    gExtSecond = 0;
    return C;
  }
  if (gKeyBuffered)
  {
    int K = gPendingKey;
    gKeyBuffered = false;
    return K;
  }
  render::present();
  if (gTextInputActive)
  {
    bool GotText = false;
    std::string Text;
    int K = render::waitKey(&GotText, &Text);
    if (render::quit)
      GameQuitFlag = true;
    if (GotText && !Text.empty())
      return static_cast<unsigned char>(Text[0]);
    return MapPlatformKey(K);
  }
  int K = render::waitKey();
  if (render::quit)
    GameQuitFlag = true;
  return MapPlatformKey(K);
}

void LoadFont(const string& FileName);
void UnloadFont();

} // namespace

// ---------------------------------------------------------------------------
// 0x10490:0x0000 QuitProgram
// ---------------------------------------------------------------------------
void QuitProgram()
{
  Answer = "0";
  GameQuitFlag = true;
}

// ---------------------------------------------------------------------------
// 0x10490: RandomInt
// ---------------------------------------------------------------------------
int RandomInt(Word n)
{
  Word R = static_cast<Word>(game.rngInt(static_cast<int>(n)));
  if (R > 0x7FFF)
    R = static_cast<Word>(R - 0x7FFF - 1);
  return R;
}

// ---------------------------------------------------------------------------
// 0x10490: PollKeys
// ---------------------------------------------------------------------------
void PollKeys(Char& Key1, Char& Key2)
{
  Byte B1, B2;
  if (KeyPressedRaw())
  {
    B1 = static_cast<Byte>(ReadKeyRaw());
    if (B1 == 0)
      B2 = static_cast<Byte>(ReadKeyRaw());
    else
      B2 = 0;
  }
  else
  {
    B1 = 0;
    B2 = 0;
  }
  Key1 = Chr(B1);
  Key2 = Chr(B2);
  if (Key1 == static_cast<Char>(27))
    EscCount = static_cast<Word>(EscCount + 1);
  else if (Ord(Key1) + Ord(Key2) > 0)
    EscCount = 0;
  if (EscCount == 2)
    QuitProgram();
}

// ---------------------------------------------------------------------------
// 0x10490: PlayMusicAndWait
// ---------------------------------------------------------------------------
void PlayMusicAndWait(const string& Tune, const string& Keys, Char& Ch)
{
  Byte EscPress;
  Char KeyBuf1, KeyBuf2;
  Char RKey;
  Integer Octave, Tempo, DelayUnit, DefLen, NoteMode;
  Integer PadInt;
  Integer NoteLen, PosI;
  Char C;
  Integer Dots;
  Char LastDigit;
  Integer Code;
  Real CalcReal;
  Char TChar;
  String<3> S3;
  Byte Staccato;
  (void)PadInt;

  // 0x10490: AdjustNote
  auto AdjustNote = [&]()
  {
    Char C2;
    C2 = Tune[PosI];
    if (C2 == '-')
    {
      PosI = PosI + 1;
      if ((NoteMode > 0) && (NoteMode != 5))
        NoteMode = NoteMode - 1;
    }
    if ((C2 == '#') || (C2 == '+'))
    {
      PosI = PosI + 1;
      if ((NoteMode < 11) && (NoteMode != 4))
        NoteMode = NoteMode + 1;
    }
  };

  // 0x10490: ParseLength
  auto ParseLength = [&]()
  {
    Char C2;
    String<3> S;
    NoteLen = DefLen;
    Dots = 0;
    C2 = Tune[PosI];
    if (PosChar(C2, "1234567890") > 0)
    {
      S = "";
      while (PosChar(C2, "1234567890") > 0)
      {
        S = S + C2;
        PosI = PosI + 1;
        C2 = Tune[PosI];
      }
      ValInt(S, NoteLen, Code);
      if (NoteLen > 0x40)
        NoteLen = 0x40;
    }
    while (C2 == '.')
    {
      Dots = Dots + 1;
      PosI = PosI + 1;
      C2 = Tune[PosI];
    }
  };

  // 0x10490: PlayNote
  auto PlayNote = [&]()
  {
    Integer I;
    Integer Dur;
    Integer Freq;
    Dur = Round(DelayUnit / static_cast<Real>(NoteLen));
    for (I = 1; I <= Dots; ++I)
      Dur = Round(Dur * 1.5);
    if (Staccato != 0)
      Dur = Round(Dur / 2.0);
    if (NoteMode <= 11)
    {
      Freq = NoteFreq[NoteMode];
      for (I = 7; I >= Octave; --I)
        Freq = Round(Freq / 2.0);
      if (SoundFlag != 0)
        crt::Sound(Freq);
    }
    else
      crt::NoSound();
    crt::Delay(Dur);
    crt::NoSound();
    if (Staccato != 0)
      crt::Delay(Dur);
  };

  // 0x10490: DoNote
  auto DoNote = [&]()
  {
    PosI = PosI + 1;
    AdjustNote();
    ParseLength();
    PlayNote();
  };

  Octave = 4;
  Tempo = 120;
  Staccato = 0;
  CalcReal = 60000.0 / Tempo * 4.0;
  DelayUnit = Round(CalcReal);
  DefLen = 4;
  Ch = static_cast<Char>(0);
  PosI = 1;
  EscPress = 0;
  while (KeyPressedRaw())
    RKey = Chr(ReadKeyRaw());
  for (;;)
  {
    if (Length(Tune) < PosI)
      break; // goto MusicDone
    PollKeys(KeyBuf1, KeyBuf2);
    if (KeyBuf1 > static_cast<Char>(0))
    {
      RKey = KeyBuf1;
      if (RKey == static_cast<Char>(27))
        EscPress = static_cast<Byte>(EscPress + 1);
      else
        EscPress = 0;
      if (EscPress == 2)
      {
        QuitProgram();
        break; // goto MusicDone
      }
      if (RKey == static_cast<Char>(19))
        SoundFlag = Ord(SoundFlag == 0);
      if (Pos(string(RKey), Keys) > 0)
      {
        Ch = RKey;
        crt::NoSound();
        break; // goto MusicDone
      }
    }
    C = Tune[PosI];
    switch (C)
    {
      case 'c':
      case 'C':
        NoteMode = 0;
        DoNote();
        break;
      case 'd':
      case 'D':
        NoteMode = 2;
        DoNote();
        break;
      case 'e':
      case 'E':
        NoteMode = 4;
        DoNote();
        break;
      case 'f':
      case 'F':
        NoteMode = 5;
        DoNote();
        break;
      case 'g':
      case 'G':
        NoteMode = 7;
        DoNote();
        break;
      case 'a':
      case 'A':
        NoteMode = 9;
        DoNote();
        break;
      case 'b':
      case 'B':
        NoteMode = 11;
        DoNote();
        break;
      case 'o':
      case 'O':
        PosI = PosI + 1;
        while (PosChar(Tune[PosI], "0123456789") > 0)
        {
          LastDigit = Tune[PosI];
          PosI = PosI + 1;
        }
        ValInt(string(LastDigit), Octave, Code);
        if (Octave > 7)
          Octave = 7;
        break;
      case '>':
        if (Octave < 11)
          Octave = Octave + 1;
        PosI = PosI + 1;
        break;
      case '<':
        if (Octave > 0)
          Octave = Octave - 1;
        PosI = PosI + 1;
        break;
      case 'l':
      case 'L':
        PosI = PosI + 1;
        ParseLength();
        DefLen = NoteLen;
        break;
      case 'p':
      case 'P':
        NoteMode = 12;
        PosI = PosI + 1;
        ParseLength();
        PlayNote();
        break;
      case 't':
      case 'T':
        PosI = PosI + 1;
        TChar = Tune[PosI];
        if (PosChar(TChar, "1234567890") > 0)
        {
          S3 = "";
          while (PosChar(TChar, "1234567890") > 0)
          {
            S3 = S3 + TChar;
            PosI = PosI + 1;
            TChar = Tune[PosI];
          }
          ValInt(S3, Tempo, Code);
          if ((Tempo > 0xFF) || (Tempo < 0))
            Tempo = 0xFF;
          else if (Tempo < 0x20)
            Tempo = 0x20;
        }
        CalcReal = 60000.0 / Tempo * 4.0;
        DelayUnit = Round(CalcReal);
        break;
      case 's':
      case 'S':
        PosI = PosI + 1;
        if (Staccato == 1)
          Staccato = 0;
        else
          Staccato = 1;
        break;
      default:
        PosI = PosI + 1;
        break;
    }
  }
  // MusicDone:
}

// ---------------------------------------------------------------------------
// 0x10490: ReadInput
// ---------------------------------------------------------------------------
void ReadInput(int a, int b, const string& Choices, string& S)
{
  struct TextInputGuard
  {
    TextInputGuard()
    {
      gTextInputActive = true;
      platform::startTextInput();
    }
    ~TextInputGuard()
    {
      platform::stopTextInput();
      gTextInputActive = false;
    }
  } TextInput;

  string Valid;
  Byte Key;
  Byte PrevKey;
  Byte NoEcho;
  Char Ch;
  (void)Ch;

  // 0x10490: ExpandChoices
  auto ExpandChoices = [&]()
  {
    Integer I, J;
    Valid = "";
    for (I = 1; I <= static_cast<Integer>(StrLen(Choices)); ++I)
    {
      if ((Choices[I] == '-') && (I < static_cast<Integer>(StrLen(Choices))))
      {
        for (J = Ord(Choices[I - 1]); J <= Ord(Choices[I + 1]); ++J)
          Valid = Valid + Chr(J);
        I = I + 1;
      }
      else
        Valid = Valid + Choices[I];
    }
  };

  // 0x10490: MatchKey
  auto MatchKey = [&](Char C) -> Boolean
  {
    Boolean Found;
    Integer I, Len;
    Boolean MatchKeyResult;
    I = 1;
    Found = false;
    Len = StrLen(Valid);
    while ((I <= Len) && (!Found))
    {
      if (Valid[I] == C)
        Found = true;
      I = I + 1;
    }
    MatchKeyResult = Found;
    return MatchKeyResult;
  };

  // 0x10490: RedrawPrompt
  auto RedrawPrompt = [&]()
  {
    Word R;
    R = SetFontColors(0, 0);
    (void)R;
    SetTextPos(static_cast<Word>(TextCursorX - 8), TextCursorY);
    DrawFontText("_");
    R = SetFontColors(3, 0);
    (void)R;
    SetTextPos(SaveX, SaveY);
    DrawFontText(S);
    SetTextPos(TextCursorX, TextCursorY);
    DrawFontText("_");
  };

  // 0x10490: AcceptKey
  auto AcceptKey = [&]() -> Boolean
  {
    Boolean AcceptKeyResult;
    if (NoEcho != 0)
      AcceptKeyResult = MatchKey(Chr(Key)) && (static_cast<Integer>(b) >= static_cast<Integer>(StrLen(S))) &&
                        (static_cast<Integer>(a) <= static_cast<Integer>(StrLen(S)));
    else
      AcceptKeyResult = (Key == 13) && (static_cast<Integer>(b) >= static_cast<Integer>(StrLen(S))) &&
                        (static_cast<Integer>(a) <= static_cast<Integer>(StrLen(S)));
    return AcceptKeyResult;
  };

  ExpandChoices();
  SetTextPos(SaveX, SaveY);
  if (render::quit)
  {
    GameQuitFlag = true;
    S = "";
    InputResult = 0;
    return;
  }
  NoEcho = Ord(b == 0);
  if (NoEcho == 0)
    DrawFontText("_");
  S = "";
  PrevKey = 0;
NextInput:
  if (render::quit)
  {
    GameQuitFlag = true;
    S = "";
    InputResult = 0;
    return;
  }
  Key = static_cast<Byte>(ReadKeyRaw());
  if (Chr(Key) == Chr(SoundKey))
  {
    InputResult = 4;
    goto InputDone;
  }
  if (MatchKey(Chr(Key)) && (static_cast<Integer>(StrLen(S)) < static_cast<Integer>(b)))
    S = S + Chr(Key);
  else if (Key == 8)
  {
    if (Length(S) != 0)
      S = Copy(S, 1, static_cast<Integer>(StrLen(S)) - 1);
  }
  if (NoEcho == 0)
    RedrawPrompt();
  if ((Key == 27) && (PrevKey == 27))
  {
    QuitProgram();
    goto InputDone;
  }
  PrevKey = Key;
  if (!AcceptKey())
    goto NextInput;
  if (NoEcho == 0)
    PascalText(SaveX, SaveY, S + " ");
  else
    S[1] = Chr(Key);
  InputResult = 0;
InputDone:;
}

// ---------------------------------------------------------------------------
// 0x10490: ReadChoice
// ---------------------------------------------------------------------------
void ReadChoice(int a, int b, const string& Choices, string& S)
{
  Boolean Special;
  EscCount = 0;
  do
  {
    ReadInput(a, b, Choices, S);
    Special = (SoundKey == 19) && (InputResult == 4);
    if (Special)
      SoundFlag = Ord(SoundFlag == 0);
  } while (!((!Special) || GameQuitFlag));
}

// ---------------------------------------------------------------------------
// 0x10490: StringWidth
// ---------------------------------------------------------------------------
Integer StringWidth(string& S)
{
  return static_cast<Integer>(Length(S) * 8);
}

// ---------------------------------------------------------------------------
// 0x10490: GetTextPos / SetTextPos
// ---------------------------------------------------------------------------
void GetTextPos(Word& X, Word& Y)
{
  X = TextCursorX;
  Y = TextCursorY;
}

void SetTextPos(Word X, Word Y)
{
  TextCursorX = X;
  TextCursorY = Y;
}

// ---------------------------------------------------------------------------
// 0x10490: SetTextMode / SetTextAttr
// ---------------------------------------------------------------------------
void SetTextMode(int Mode)
{
  Word R;
  R = static_cast<Word>(Mode);
  (void)R;
}

void SetTextAttr(Word A, Word B)
{
  Word R;
  R = SetFontColors(A, B);
  (void)R;
}

// ---------------------------------------------------------------------------
// 0x10490: DrawFontText
// ---------------------------------------------------------------------------
void DrawFontText(const string& S)
{
  Word R;
  R = 0;
  (void)R;
  render::text(TextCursorX, TextCursorY, S.toStd(), gTextForeground, gTextBackground);
  TextCursorX = static_cast<Word>(TextCursorX + StrLen(S) * 8);
}

// ---------------------------------------------------------------------------
// 0x10490: LoadFont / UnloadFont (implementation section)
// ---------------------------------------------------------------------------
namespace
{

void LoadFont(const string& FileName)
{
  Word R;
  (void)FileName;
  FontHandle = 1;
  if (FontHandle < 1)
    std::exit(0xCB);
  R = static_cast<Word>(FontHandle);
  (void)R;
  R = SetFontColors(3, 0);
  (void)R;
}

void UnloadFont()
{
  Word R;
  R = 0;
  FontHandle = 0;
  if (R != 0)
    DrawFontText("Problem unloading font.");
}

} // namespace

// ---------------------------------------------------------------------------
// 0x10490: PlayTone / PlayRandomTone
// ---------------------------------------------------------------------------
void PlayTone(Integer StartFreq, Integer EndFreq, Integer Duration, Boolean KeepSound)
{
  Integer Step;
  Real Ratio;
  Integer DelayTime, Diff, Count;

  Diff = Abs(EndFreq - StartFreq);
  if (Duration != 0)
    Ratio = Abs(static_cast<Real>(Diff) / Duration);
  else
    Ratio = 0.0;
  Step = 1;
  DelayTime = Duration;
  if (Abs(Ratio) == 0.0)
  {
    Step = 1;
    DelayTime = Duration;
  }
  if ((Abs(Ratio) < 1.0) && (Ratio != 0.0))
  {
    Step = 1;
    DelayTime = Round(static_cast<Real>(Duration) / Diff);
  }
  if (Abs(Ratio) > 1.0)
  {
    Step = Round(Ratio);
    DelayTime = 1;
  }
  if (StartFreq < EndFreq)
  {
    Count = 0;
    do
    {
      Count = Count + 1;
      if (SoundFlag != 0)
        crt::Sound(StartFreq);
      crt::Delay(DelayTime);
      StartFreq = static_cast<Integer>(StartFreq + Step);
    } while (!((Count * DelayTime >= Duration) || (StartFreq >= EndFreq)));
  }
  else
  {
    Count = 0;
    do
    {
      Count = Count + 1;
      if (SoundFlag != 0)
        crt::Sound(StartFreq);
      crt::Delay(DelayTime);
      StartFreq = static_cast<Integer>(StartFreq - Step);
    } while (!((Count * DelayTime >= Duration) || (StartFreq <= EndFreq)));
  }
  if (!KeepSound)
    crt::NoSound();
}

void PlayRandomTone(Integer Base, Integer Top, Integer Count)
{
  Integer Diff, I, Freq, J;
  Diff = Abs(Top - Base);
  I = 0;
  while (I <= Count)
  {
    I = I + 1;
    for (J = 1; J <= 4; ++J)
    {
      Freq = static_cast<Integer>(Base + game.rngInt(Diff));
      if (SoundFlag != 0)
        crt::Sound(Freq);
    }
  }
  crt::NoSound();
}

// ---------------------------------------------------------------------------
// 0x10490: GetJoystickPosition / DetectJoystick
// ---------------------------------------------------------------------------
void GetJoystickPosition(Byte Channel, Integer& A, Integer& B, Byte& B1, Byte& B2)
{
  Byte M1, M2, X1, X2;
  int IX = 0, IY = 0, IB1 = 0, IB2 = 0;
  A = 0;
  B = 0;
  if (Channel == 1)
  {
    M1 = 1;
    M2 = 2;
    X1 = 0x10;
    X2 = 0x20;
  }
  else
  {
    M1 = 4;
    M2 = 8;
    X1 = 0x40;
    X2 = 0x80;
  }
  (void)M1;
  (void)M2;
  (void)X1;
  (void)X2;
  render::joystickGetPosition(Channel, IX, IY, IB1, IB2);
  A = static_cast<Integer>(IX);
  B = static_cast<Integer>(IY);
  B1 = static_cast<Byte>(IB1);
  B2 = static_cast<Byte>(IB2);
}

Boolean DetectJoystick()
{
  Integer I;
  Integer A, B;
  Byte B1, B2;
  Boolean DetectJoystickResult;
  DetectJoystickResult = true;
  for (I = 1; I <= 100; ++I)
  {
    GetJoystickPosition(1, A, B, B1, B2);
    if ((B1 != 0) || (B2 != 0))
      DetectJoystickResult = false;
  }
  return DetectJoystickResult;
}

// ---------------------------------------------------------------------------
// 0x10490: FatalDiskError / HandleDiskError
// ---------------------------------------------------------------------------
void FatalDiskError(Byte Code)
{
  Char Ch;
  string Tmp;
  string S;
  DrawResultPanel(0x2E, 0x50, 0x112, 0x85);
  switch (Code)
  {
    case 5:
      PascalText(0x3A, 0x5A, "   File access denied.");
      break;
    case 0x96:
      PascalText(0x3A, 0x5A, "   Please remove write\\protection from the disk.");
      break;
    case 0x98:
      PascalText(0x3A, 0x5A, " Please insert the disk.");
      break;
    default:
      Str(Code, Tmp);
      S = "    Disk error: " + Tmp;
      PascalText(0x3A, 0x5A, S);
      break;
  }
  PascalText(0x3A, 0x78, "Press any key to continue.");
  Ch = static_cast<Char>(ReadKeyRaw());
  (void)Ch;
  RestorePalette();
}

Word HandleDiskError()
{
  Integer Code, Retry;
  Word HandleDiskErrorResult;
  HandleDiskErrorResult = 1;
  Code = 0; // IOResult is not exposed by the C++ file layer.
  if (Code == 0)
    return HandleDiskErrorResult;
  Retry = 0;
  HandleDiskErrorResult = 2;
  if (Code == 5)
  {
    FatalDiskError(5);
    HandleDiskErrorResult = 3;
  }
  else if (Code == 0xA2)
  {
    crt::Delay(100);
    Retry = Retry + 1;
    if (Retry >= 5)
    {
      FatalDiskError(0xA2);
      HandleDiskErrorResult = 3;
    }
  }
  else
    FatalDiskError(static_cast<Byte>(Code));
  return HandleDiskErrorResult;
}

// ---------------------------------------------------------------------------
// 0x10490: PascalTextXY / PascalText
// ---------------------------------------------------------------------------
void PascalTextXY(int X, int Y, const string& S, int Color)
{
  (void)Color;
  SetTextPos(static_cast<Word>(X), static_cast<Word>(Y));
  DrawFontText(S);
}

void PascalText(int X, int Y, const string& Sin, int Color)
{
  string S = Sin;
  string Tmp;
  Integer P;
  (void)Color;
  SetTextPos(static_cast<Word>(X), static_cast<Word>(Y));
  do
  {
    P = Pos("\\", S);
    if (P == 0)
      DrawFontText(S);
    else
    {
      if (P > 1)
      {
        Tmp = Copy(S, 1, P - 1);
        DrawFontText(Tmp);
      }
      Delete(S, 1, P);
    }
    Y = Y + 9;
    GetTextPos(SaveX, SaveY);
    SetTextPos(static_cast<Word>(X), static_cast<Word>(Y));
  } while (P != 0);
  CursorX = static_cast<Word>(X);
  CursorY = static_cast<Word>(Y);
}

// ---------------------------------------------------------------------------
// 0x10490: ClearRegion
// ---------------------------------------------------------------------------
void ClearRegion(int X1, int Y1, int X2, int Y2)
{
  if (X2 < X1 || Y2 < Y1)
    return;
  if (render::cgaMode)
  {
    for (int Y = Y1; Y <= Y2; ++Y)
      for (int X = X1; X <= X2; ++X)
        render::cgaFb[static_cast<size_t>(Y) * 640 + X] = 0;
    return;
  }
  render::fillRect(X1, Y1, X2 - X1 + 1, Y2 - Y1 + 1, 0);
}

// ---------------------------------------------------------------------------
// 0x10490: WaitSpace / GetKey
// ---------------------------------------------------------------------------
void WaitSpace()
{
  Pointer Img;
  string S;
  Word Size;
  Word Code;

  Size = ImageSize(1, 190, 318, 199);
  Img = GetImageRegion(1, 190, 318, 199, Size);
  ClearRegion(1, 190, 318, 198);
  crt::GotoXY(1, 0x19);
  PascalTextXY(0x37, 0xBF, PressSpace);
  ReadChoice(0, 0, string(" ") + Chr(13), S);
  PutImageRegion(1, 190, Img);
  std::free(Img);
  Code = 0;
  (void)Code;
}

void GetKey(Char& Key)
{
  Integer X, Y;
  Byte B1, B2;
  X = 0;
  Y = 0;
  B1 = 0;
  B2 = 0;
  Key = static_cast<Char>(0);
  if (JoystickSaved == 0)
  {
    GetJoystickPosition(1, X, Y, B1, B2);
    if (JoyXMin <= JoyXMax)
    {
      if (X <= JoyXMin)
        X = 0;
      else if (X < JoyXMax)
        X = 1;
      else
        X = 2;
    }
    else
    {
      if (X >= JoyXMin)
        X = 0;
      else if (X > JoyXMax)
        X = 1;
      else
        X = 2;
    }
    if (JoyYMin <= JoyYMax)
    {
      if (Y <= JoyYMin)
        Y = 0;
      else if (Y < JoyYMax)
        Y = 1;
      else
        Y = 2;
    }
    else
    {
      if (Y >= JoyYMin)
        Y = 0;
      else if (Y > JoyYMax)
        Y = 1;
      else
        Y = 2;
    }
  }
  if ((JoystickCalibrated != 0) && (JoystickSaved == 0) && (X < 200) && (Y < 200))
  {
    if ((X != LastJoyX) || (Y != LastJoyY))
      Key = Chr(0x37 - Y * 3 + X);
    LastJoyX = X;
    LastJoyY = Y;
    if ((B2 != 0) && (LastButton2 == 0))
      Key = static_cast<Char>(13);
    LastButton2 = B2;
    if ((B1 != 0) && (LastButton1 == 0))
      Key = static_cast<Char>(' ');
    LastButton1 = B1;
  }
  PollKeys(KeyOne, KeyTwo);
  if (GameQuitFlag)
    return;
  if (KeyOne > static_cast<Char>(0))
    Key = KeyOne;
  if (KeyTwo > static_cast<Char>(0))
    Key = Chr(Ord(KeyTwo) + 0x80);
}

// ---------------------------------------------------------------------------
// 0x10490: ParseChoice
// ---------------------------------------------------------------------------
Integer ParseChoice(const string& S)
{
  Word N;
  Integer NI;
  Integer Code;
  ValInt(S, NI, Code);
  N = static_cast<Word>(NI);
  (void)Code;
  return static_cast<Integer>(N);
}

void ParseChoice(const string& S, int& Choice)
{
  int Code = 0;
  Val(S, Choice, Code);
  if (Code != 0)
    Choice = 0;
}

// ---------------------------------------------------------------------------
// 0x10490: WrapText
// ---------------------------------------------------------------------------
string WrapText(int W, const string& Sin)
{
  string S = Sin;
  string WordPart, Line, Candidate, Out;
  Integer LastW, P;

  Out = "";
WrapOuter:
  if (StringWidth(S) <= W)
    goto WrapDone;
  while (S[1] == ' ')
    Delete(S, 1, 1);
  Line = "";
WrapInner:
  P = Pos(" ", S);
  if ((P == 0) || ((W / 8 + 1) < P))
  {
    P = W / 9;
    Insert(string(" "), S, P);
  }
  WordPart = Copy(S, 1, P - 1);
  Candidate = Line + ' ' + WordPart;
  LastW = StringWidth(Candidate);
  if (LastW <= W)
  {
    Delete(S, 1, P);
    if (Length(Line) > 0)
      Line = Line + ' ';
    Line = Line + WordPart;
  }
  if (LastW <= W)
    goto WrapInner;
  Out = Out + Line + '\\';
  goto WrapOuter;
WrapDone:
  return Out + S;
}

// ---------------------------------------------------------------------------
// 0x10490: CenteredText
// ---------------------------------------------------------------------------
void CenteredText(const string& S, int X, int Y)
{
  string Tmp = S;
  SetTextPos(static_cast<Word>(X - Trunc(StringWidth(Tmp) / 2)), static_cast<Word>(Y));
  DrawFontText(S);
}

// ---------------------------------------------------------------------------
// 0x10490: ReadLine
// ---------------------------------------------------------------------------
void ReadLine(string& S)
{
  Word X, Y;
  X = SaveX;
  Y = SaveY;
  do
  {
    SaveX = X;
    SaveY = Y;
    SetTextPos(X, Y);
    DrawFontText("   ");
    ReadInput(1, 3, "YESNOyesno", S);
    if (GameQuitFlag)
      return;
  } while (!((S[1] == 'Y') || (S[1] == 'y') || (S[1] == 'N') || (S[1] == 'n')));
  S = UpCase(S[1]);
}

// ---------------------------------------------------------------------------
// 0x10490: DrawRiverShape / CountLines
// ---------------------------------------------------------------------------
void DrawRiverShape(Word X1, Word Y1, Word X2, Word Y2, Word Color)
{
  Word I;
  graph::SetColor(Color);
  for (I = 0; I <= 2; ++I)
  {
    graph::Line(X1 + 3 - I, Y1 + 1 + I, X1 + 3 - I, Y2 - 1 - I);
    graph::Line(X1 + 3 - I, Y2 - 1 - I, X2 - 3 + I, Y2 - 1 - I);
    graph::Line(X2 - 3 + I, Y2 - 1 - I, X2 - 3 + I, Y1 + 1 + I);
    graph::Line(X2 - 3 + I, Y1 + 1 + I, X1 + 3 - I, Y1 + 1 + I);
  }
  graph::Line(X1 + 4, Y1 + 1, X1 + 4, Y2 - 1);
  graph::Line(X2 - 4, Y1 + 1, X2 - 4, Y2 - 1);
  CursorX = static_cast<Word>(X1 + 0xD);
  CursorY = static_cast<Word>(Y1 + 7);
}

Word CountLines(const string& S)
{
  Integer I, Count;
  Count = 0;
  for (I = 1; I <= Length(S); ++I)
    if (S[I] == '\\')
      Count = Count + 1;
  return static_cast<Word>(Count);
}

// ---------------------------------------------------------------------------
// 0x10490: InitScreen / HideCursor
// ---------------------------------------------------------------------------
void InitScreen(Word A, Word B)
{
  TextTop = static_cast<Word>(A + 0x13);
  TextBottom = B;
  DrawImage(BannerImage, DrawRectRec, 8, A);
  DrawImage(BannerImage, DrawRectRec, 8, B);
}

void HideCursor()
{
  ClearRegion(0, TextTop, 0x13F, TextBottom);
}

// ---------------------------------------------------------------------------
// 0x10490: DrawResultPanel / RestorePalette
// ---------------------------------------------------------------------------
void DrawResultPanel(Word X1, Word Y1, Word X2, Word Y2)
{
  SavedImageSize = ImageSize(X1, Y1, X2, Y2);
  SavedImage = GetImageRegion(X1, Y1, X2, Y2, SavedImageSize);
  ClearRegion(X1, Y1, X2, Y2);
  DrawRiverShape(X1, Y1, X2, Y2, 3);
  PanelX = X1;
  PanelY = Y1;
  PanelActive = PanelDefaultOn;
}

void RestorePalette()
{
  PutImageRegion(PanelX, PanelY, SavedImage);
  std::free(SavedImage);
  SavedImage = nullptr;
  PanelActive = PanelDefaultOff;
}

// ---------------------------------------------------------------------------
// 0x10490: GetLocationName
// ---------------------------------------------------------------------------
TStr27 GetLocationName(Byte Index)
{
  String<27> Tmp;
  Tmp = LocationNames[Index];
  if (Tmp[1] == 't')
    Delete(Tmp, 1, 4);
  return Tmp;
}

// ---------------------------------------------------------------------------
// 0x10490: ReadGameRecords / WriteGameRecords
// ---------------------------------------------------------------------------
void ReadGameRecords(TSaveArray& Recs)
{
  Word Code;
  Word I;
  Code = HandleDiskError();
  if (Code != 3)
  {
    std::vector<savefmt::GameRecord> FileRecs = savefmt::readGameRecords("games.rec");
    for (I = 0; I <= 39; ++I)
    {
      if (I < FileRecs.size())
        std::memcpy(&Recs[I], FileRecs[I].data(), sizeof(TSaveRecord));
      else
        std::memset(&Recs[I], 0, sizeof(TSaveRecord));
    }
  }
  else
    Recs[0].Valid = 0;
}

void WriteGameRecords(TSaveArray Recs)
{
  Word Code;
  Word I;
  Code = HandleDiskError();
  if (Code != 3)
  {
    std::vector<savefmt::GameRecord> FileRecs(40);
    for (I = 0; I <= 39; ++I)
      std::memcpy(FileRecs[I].data(), &Recs[I], sizeof(TSaveRecord));
    savefmt::writeGameRecords(FileRecs, "games.rec");
  }
}

// ---------------------------------------------------------------------------
// 0x10490: SelectSavedGame
// ---------------------------------------------------------------------------
void SelectSavedGame(TStr6 Prefix, Integer& Slot)
{
  Integer Last, I, Row, StartIdx, EndIdx;
  Char Ch;
  String<6> RangeStr;
  String<27> Lines[40];
  String<27> Locs[40];
  Byte Pad[128];
  TSaveRecord TempRec;
  TSaveArray Recs;

  (void)Row;
  (void)Ch;
  (void)Pad;
  Last = 0;
  ReadGameRecords(Recs);
  for (I = 0; I <= 39; ++I)
    if (Recs[I].Valid > 0)
    {
      Last = I;
      Str(I + 1, Lines[I], 2);
      TempRec = Recs[I];
      Lines[I] = Lines[I] + ". " + TempRec.Leader;
      Locs[I] = GetLocationName(TempRec.Location);
    }
  graph::ClearDevice();
  CenteredText(Prefix + "Saved Games", 0xA0, 0);
  PascalText(0x24, 0x12, "Leader");
  graph::SetColor(1);
  graph::Line(0x24, 0x1C, SaveX, 0x1C);
  PascalText(0x82, 0x12, "Current location");
  graph::Line(0x82, 0x1C, SaveX, 0x1C);
  if (Last >= 9)
    RangeStr = "90";
  else
    Str(Last + 1, RangeStr);
  RangeStr = "1-" + RangeStr;
  StartIdx = 0;
  while (StartIdx <= Last)
  {
    ClearRegion(0, 0x23, 0x13F, 0xC7);
    CursorX = 8;
    CursorY = 0x23;
    if (StartIdx + 11 < Last)
      EndIdx = StartIdx + 11;
    else
      EndIdx = Last;
    for (I = StartIdx; I <= EndIdx; ++I)
      PascalText(CursorX, CursorY, Lines[I]);
    CursorX = 0x82;
    CursorY = 0x23;
    for (I = StartIdx; I <= EndIdx; ++I)
      PascalText(CursorX, CursorY, Locs[I]);
    StartIdx = EndIdx + 1;
    if (EndIdx != Last)
      WaitSpace();
    if (GameQuitFlag)
      return;
  }
  do
  {
    PascalText(8, 0xA8, "Which game? ");
    ClearRegion(SaveX, SaveY, SaveX + 0x10, SaveY + 8);
    ReadChoice(1, 2, RangeStr, Answer);
    if (GameQuitFlag)
      return;
  } while (!(((ParseChoice(Answer) - 1) <= Last) && ((ParseChoice(Answer) - 1) >= 0)));
  Slot = ParseChoice(Answer) - 1;
}

// ---------------------------------------------------------------------------
// 0x10490: ReadHighScores / WriteHighScores
// ---------------------------------------------------------------------------
void ReadHighScores()
{
  Integer I;
  Word Code;
  std::vector<HighScore> Defaults;
  for (I = 1; I <= 10; ++I)
  {
    HighScore H;
    H.name = DefaultHighScores[I].Name.toStd();
    H.score = static_cast<uint16_t>(DefaultHighScores[I].Score);
    Defaults.push_back(H);
  }
  Code = HandleDiskError();
  if (Code == 1)
  {
    std::vector<HighScore> Recs = savefmt::readHighScores(Defaults, "hiscores.rec");
    for (I = 1; I <= 10; ++I)
    {
      if (static_cast<size_t>(I - 1) < Recs.size())
      {
        HighScores[I].Name = Recs[I - 1].name;
        HighScores[I].Score = static_cast<Integer>(Recs[I - 1].score);
      }
    }
  }
  else
    HighScores = DefaultHighScores;
}

void WriteHighScores()
{
  Integer I;
  Word Code;
  if (GameQuitFlag)
    return;
  Code = HandleDiskError();
  if (Code == 1)
  {
    std::vector<HighScore> Recs;
    for (I = 1; I <= 10; ++I)
    {
      HighScore H;
      H.name = HighScores[I].Name.toStd();
      H.score = static_cast<uint16_t>(HighScores[I].Score);
      Recs.push_back(H);
    }
    savefmt::writeHighScores(Recs, "hiscores.rec");
  }
}

// ---------------------------------------------------------------------------
// 0x10490: ReadWriteTombstone
// ---------------------------------------------------------------------------
void ReadWriteTombstone(TTombstone& Rec, Boolean WriteFlag)
{
  Word Idx;
  Word I;
  TTombstone Data[2];
  Word Code;

  if (CurrentLandmark < 8)
    Idx = 0;
  else
    Idx = 1;
  if (GameQuitFlag)
    return;
  Code = HandleDiskError();
  if (Code == 1)
  {
    std::array<savefmt::TombstoneRecord, 2> FileRecs = savefmt::readTombstoneRecords("TOMB.REC");
    for (I = 0; I <= 1; ++I)
      std::memcpy(&Data[I], FileRecs[I].data(), sizeof(TTombstone));
  }
  else
  {
    for (I = 0; I <= 1; ++I)
    {
      Data[I].F0 = 0;
      Data[I].F1 = 0;
      Data[I].F2 = 0;
      Data[I].Name = "";
      Data[I].Epitaph = "";
    }
  }
  if (!WriteFlag)
    Rec = Data[Idx];
  else
  {
    Data[Idx] = Rec;
    std::array<savefmt::TombstoneRecord, 2> FileRecs;
    for (I = 0; I <= 1; ++I)
      std::memcpy(FileRecs[I].data(), &Data[I], sizeof(TTombstone));
    savefmt::writeTombstoneRecords(FileRecs, "TOMB.REC");
  }
}

// ---------------------------------------------------------------------------
// 0x10490: DrawTombstone
// ---------------------------------------------------------------------------
void DrawTombstone(TTombstone Rec)
{
  String<42> Line1, Line2, Line3;
  Integer P;
  Word Pad;
  Word FontResult, FillColor, LineColor;
  (void)Pad;

  if (GraphicsColourFlag != 0)
  {
    FillColor = 0x6A;
    LineColor = 0x15;
  }
  else
  {
    FillColor = 1;
    LineColor = 2;
  }
  Line2 = "";
  Line3 = "";
  Line1 = WrapText(0x8C, Rec.Epitaph);
  P = Pos("\\", Line1);
  if (P > 0)
  {
    Line2 = Copy(Line1, P + 1, 40);
    Line1 = Copy(Line1, 1, P - 1);
    P = Pos("\\", Line2);
    if (P > 0)
    {
      Line3 = Copy(Line2, P + 1, 40);
      Line2 = Copy(Line2, 1, P - 1);
    }
  }
  else
  {
    Line2 = Line1;
    Line1 = "";
  }
  graph::ClearDevice();
  graph::SetFillStyle(1, FillColor);
  graph::Bar(0, 0x62, 0x13F, 0xBD);
  graph::SetFillStyle(1, 15);
  graph::Bar(0x64, 0x64, 0x118, 0xA5);
  graph::SetFillStyle(1, LineColor);
  graph::SetColor(LineColor);
  PieSliceShape(0xB8, 0x64, 0x5A, 0xB4, 0x5A, LineColor, LineColor);
  FillPolyShape(4, TombstonePoly, LineColor);
  graph::SetFillStyle(1, 15);
  graph::SetColor(15);
  PieSliceShape(0xBE, 0x64, 0, 0xB4, 0x5A, 15, 15);
  graph::Line(0x64, 0x64, 0x64, 0xA5);
  FontResult = SetFontColors(0, 3);
  (void)FontResult;
  CenteredText("Here lies", 0xBC, 0x46);
  CenteredText(Rec.Name, 0xBC, 0x51);
  CenteredText(Line1, 0xBC, 0x69);
  CenteredText(Line2, 0xBC, 0x72);
  CenteredText(Line3, 0xBC, 0x7B);
  FontResult = SetFontColors(3, 0);
  (void)FontResult;
}

// ---------------------------------------------------------------------------
// 0x10490: DrawTopTenTable
// ---------------------------------------------------------------------------
void DrawTopTenTable(const string& Title, TScoreTable& Table, Word Count)
{
  TScoreTable& Scores = Table;
  Word I;
  Integer Score;
  Word Y;

  CenteredText(Title, 0xA0, 8);
  PascalText(0, 0x1F, "  Name            Points    Rating\\\\");
  Y = static_cast<Word>(CursorY - Count - 1);
  CursorY = Y;
  for (I = 1; I <= 10; ++I)
    PascalText(8, CursorY, Scores[I].Name);
  CursorY = Y;
  for (I = 1; I <= 10; ++I)
  {
    Score = Scores[I].Score;
    if (Score < 0x7FFF)
      Str(Score, Answer, 5);
    else
      Answer = "";
    if ((Score >= 0) && (Score <= 0xBB7))
      Answer = Answer + "   Greenhorn";
    else if ((Score >= 0xBB8) && (Score <= 0x176F))
      Answer = Answer + "   Adventurer";
    else if ((Score >= 0x1770) && (Score <= 0x7530))
      Answer = Answer + "   Trail guide";
    PascalText(0x90, CursorY, Answer);
  }
}

// ---------------------------------------------------------------------------
// 0x10490: DrawMainMenu
// ---------------------------------------------------------------------------
void DrawMainMenu()
{
  graph::ClearDevice();
  DrawImage(BannerImage, BannerRectRec, 8, 0);
  InitScreen(0x1E, 0xA5);
}

// ---------------------------------------------------------------------------
// 0x10490: GetDateString / FormatMoney
// ---------------------------------------------------------------------------
TStr18 GetDateString()
{
  String<10> MonthStr, DayStr, YearStr;
  MonthStr = MonthNames[Month];
  Str(Day, DayStr);
  Str(Year, YearStr);
  return MonthStr + " " + DayStr + ", " + YearStr;
}

TStr8 FormatMoney(Real Amount, Boolean Pad)
{
  TStr8 S;
  Str(Amount, S, 8, 2);
  while (S[1] == ' ')
    Delete(S, 1, 1);
  S = string('$') + S;
  while ((Length(S) < 8) && (Pad == true))
    S = ' ' + S;
  return S;
}

// ---------------------------------------------------------------------------
// 0x10490: WeatherName / HealthName / PaceName / RationName
// ---------------------------------------------------------------------------
TStr10 WeatherName()
{
  return WeatherNames[WeatherIndex];
}

TStr10 HealthName()
{
  return HealthNames[Trunc(Health / 35.0)];
}

TStr10 PaceName()
{
  return PaceNames[Pace];
}

TStr10 RationName()
{
  return RationNames[Rations];
}

// ---------------------------------------------------------------------------
// 0x10490: AliveCount / GetTemperature / TempChangeProb
// ---------------------------------------------------------------------------
Byte AliveCount()
{
  Byte I, C;
  C = 0;
  for (I = 0; I <= 4; ++I)
    if (PartyStatus[I] < 0xFF)
      C = C + 1;
  return C;
}

Integer GetTemperature()
{
  return static_cast<Integer>(TempTable(ClimateZone, Month * 2 - 1) - 50);
}

Real TempChangeProb()
{
  return (TempTable(ClimateZone, Month * 2) - 30) * 0.003;
}

// ---------------------------------------------------------------------------
// 0x10490: LossAnimation
// ---------------------------------------------------------------------------
void LossAnimation()
{
  if (SoundFlag != 0)
  {
    PlayTone(20, 220, 30, false);
    crt::Delay(30);
    PlayTone(300, 20, 50, false);
    crt::Delay(30);
    PlayTone(150, 20, 70, false);
    PlayRandomTone(200, 2200, 700);
    PlayRandomTone(2000, 10000, 2000);
    PlayRandomTone(3000, 20000, 1000);
  }
  else
    crt::Delay(500);
}

// ---------------------------------------------------------------------------
// 0x10490: RemovePartyMember
// ---------------------------------------------------------------------------
void RemovePartyMember(Byte Index)
{
  Byte Last;
  String<10> Tmp;

  if (Index == 0)
  {
    PartyAbort = 1;
    return;
  }
  if (Health > 105.0)
    Health = 105.0;
  Last = static_cast<Byte>(AliveCount() - 1);
  PartyStatus[Index] = PartyStatus[Last];
  PartyStatus[Last] = 0xFF;
  PartyDays[Index] = PartyDays[Last];
  Tmp = PartyNames[Index];
  PartyNames[Index] = PartyNames[Last];
  PartyNames[Last] = Tmp;
}

// ---------------------------------------------------------------------------
// 0x10490: LoadResourceRecord / StoreResourceRecord
// ---------------------------------------------------------------------------
void LoadResourceRecord(TResourceRecord& R)
{
  R[0] = OxenCount;
  R[1] = ClothingCount;
  R[2] = Bullets;
  R[3] = WagonWheels;
  R[4] = WagonAxles;
  R[5] = WagonTongues;
  R[6] = FoodPounds;
}

void StoreResourceRecord(TResourceRecord& R)
{
  OxenCount = R[0];
  ClothingCount = static_cast<Byte>(Round(R[1]));
  Bullets = static_cast<Integer>(Round(R[2]));
  WagonWheels = static_cast<Byte>(Round(R[3]));
  WagonAxles = static_cast<Byte>(Round(R[4]));
  WagonTongues = static_cast<Byte>(Round(R[5]));
  FoodPounds = static_cast<Integer>(Round(R[6]));
}

// ---------------------------------------------------------------------------
// 0x10490: ResourceLossLine
// ---------------------------------------------------------------------------
TStr27 ResourceLossLine(Word Index, Integer Count)
{
  String<27> S;
  String<10> Num;

  S = ResourceNames[Index];
  if (Count == 1)
  {
    switch (Index)
    {
      case 0:
        Delete(S, 3, 2);
        break;
      case 1:
        Delete(S, 4, 1);
        break;
      default:
        Delete(S, Pos("s", S), 1);
        break;
    }
  }
  Str(Count, Num);
  return Num + " " + S;
}

// ---------------------------------------------------------------------------
// 0x10490: DrownPeople
// ---------------------------------------------------------------------------
string DrownPeople(Real P)
{
  string S;
  Integer Alive, First, I;

  S = "";
  Alive = AliveCount();
  if (Alive > 1)
    First = 1;
  else
    First = 0;
  for (I = Alive - 1; I >= First; --I)
  {
    if (RandomReal() < P)
    {
      S = S + PartyNames[I] + " (drowned)\\";
      RemovePartyMember(static_cast<Byte>(I));
      DrownedCount = static_cast<Integer>(DrownedCount + 1);
      if (DrownedCount > 10)
        P = 0.0;
    }
  }
  return S;
}

// ---------------------------------------------------------------------------
// 0x10490: LoseOxen
// ---------------------------------------------------------------------------
string LoseOxen(Real P)
{
  Integer Oxen, I, Lost;
  string S;

  Oxen = Trunc(OxenCount + 0.5);
  Lost = 0;
  if (Oxen > 0)
    for (I = 1; I <= Oxen; ++I)
      if (RandomReal() < P)
        Lost = Lost + 1;
  Str(Lost, Answer);
  S = "";
  switch (Lost)
  {
    case 0:
      S = "";
      break;
    case 1:
      S = Answer + " ox\\";
      break;
    default:
      if ((Lost >= 2) && (Lost <= 20))
        S = Answer + " oxen\\";
      break;
  }
  if (Lost > 0)
    DrownedCount = static_cast<Integer>(DrownedCount + 1);
  OxenCount = Oxen - Lost;
  if (OxenCount < 0.0)
    OxenCount = 0.0;
  return S;
}

// ---------------------------------------------------------------------------
// 0x10490: LoseSupplies
// ---------------------------------------------------------------------------
string LoseSupplies(Real P)
{
  string S;
  TResourceRecord R;
  Word I;
  Integer N;

  S = "";
  LoadResourceRecord(R);
  for (I = 1; I <= 6; ++I)
  {
    if ((R[I] > 0.0) && (RandomReal() < P))
    {
      N = RandomInt(static_cast<Word>(Trunc(R[I]))) + 1;
      R[I] = R[I] - N;
      S = S + ResourceLossLine(I, N) + '\\';
      DrownedCount = static_cast<Integer>(DrownedCount + 1);
    }
  }
  StoreResourceRecord(R);
  return S;
}

// ---------------------------------------------------------------------------
// 0x10490: WaitEnter
// ---------------------------------------------------------------------------
void WaitEnter()
{
  Pointer Img;
  string S;
  Word Size;

  Size = ImageSize(1, 0xBE, 0x13E, 0xC6);
  Img = GetImageRegion(1, 0xBE, 0x13E, 0xC6, Size);
  ClearRegion(1, 0xBE, 0x13E, 0xC6);
  crt::GotoXY(1, 0x19);
  PascalTextXY(0x37, 0xC0, PressSpace);
  ReadChoice(0, 0, string(" ") + Chr(13), S);
  EnterFlag = Ord(S[1] == static_cast<Char>(13));
  PutImageRegion(1, 0xBE, Img);
  std::free(Img);
}

// ---------------------------------------------------------------------------
// 0x10490: ShowSupplies
// ---------------------------------------------------------------------------
void ShowSupplies(Byte MoneyFlag)
{
  TResourceRecord R;
  Word X, Y, I;
  TStr8 S;

  LoadResourceRecord(R);
  CenteredText("Your Supplies", 0xA0, 10);
  PascalText(0x5A, 0x1E, "oxen             ");
  X = static_cast<Word>(SaveX - 4);
  Y = SaveY;
  ClearRegion(X, Y, 0x13F, Y + 0x41);
  for (I = 1; I <= 6; ++I)
    PascalText(CursorX, CursorY, ResourceNames[I]);
  if (MoneyFlag != 0)
    PascalText(CursorX, CursorY, "money left");
  CursorX = X;
  CursorY = Y;
  for (I = 0; I <= 6; ++I)
  {
    Str(Trunc(R[I] + 0.5), S, 4);
    PascalText(CursorX, CursorY, S);
  }
  if (MoneyFlag != 0)
    PascalText(CursorX - 10, CursorY, FormatMoney(Money, true));
}

// ---------------------------------------------------------------------------
// 0x10490: DrawMessagePanel
// ---------------------------------------------------------------------------
void DrawMessagePanel(const string& S, Word Offset)
{
  Integer W;
  string Tmp = S;
  W = StringWidth(Tmp) + 0x1E;
  DrawResultPanel(static_cast<Word>(160 - Trunc(W / 2)), static_cast<Word>(Offset + 0x47),
                  static_cast<Word>(160 + Trunc(W / 2)), static_cast<Word>(Offset + 0x5A));
  CenteredText(S, 0xA0, CursorY);
}

// ---------------------------------------------------------------------------
// 0x10490: SelectRandomPerson
// ---------------------------------------------------------------------------
void SelectRandomPerson(Byte& Index)
{
  Byte R, Count;
  Count = AliveCount();
  R = static_cast<Byte>(RandomInt(Count));
  do
  {
    if (R < Count - 1)
      R = R + 1;
    else
      R = 0;
  } while (!(PartyStatus[R] < 0xFF));
  if ((R == 0) && (Count > 1))
    Index = 1;
  else
    Index = R;
}

// ---------------------------------------------------------------------------
// 0x10490: RandomIllness
// ---------------------------------------------------------------------------
void RandomIllness()
{
  Byte Person;
  string S;
  Byte Ill;
  Byte OldActive;
  Word OldX, OldY, OldSize;
  Pointer OldPtr;

  HealthAdj = 0x14;
  Ill = static_cast<Byte>(RandomInt(6) + 3);
  SelectRandomPerson(Person);
  S = PartyNames[Person] + " has ";
  if (PartyStatus[Person] > 0)
  {
    S = S + "died.";
    RemovePartyMember(Person);
  }
  else
  {
    S = S + IllnessNames[Ill] + ".";
    PartyStatus[Person] = Ill;
    PartyDays[Person] = 10;
  }
  OldActive = PanelActive;
  if (OldActive != 0)
  {
    OldX = PanelX;
    OldY = PanelY;
    OldSize = SavedImageSize;
    OldPtr = SavedImage;
  }
  DrawMessagePanel(S, 0x13);
  WaitEnter();
  RestorePalette();
  if (OldActive != 0)
  {
    PanelX = OldX;
    PanelY = OldY;
    SavedImageSize = OldSize;
    SavedImage = OldPtr;
    PanelActive = 1;
  }
}

// ---------------------------------------------------------------------------
// 0x10490: AddDay
// ---------------------------------------------------------------------------
void AddDay(ShortInt Flag)
{
  Word I;
  Integer FlagB;
  Integer HealthFactor;
  Integer TempFactor;
  Real RPart, RFood, RBase;

  auto NeededFood = [&]() -> Integer
  {
    return (3 - Rations) * AliveCount();
  };

  Day = static_cast<Byte>(Day + 1);
  if (Day > DaysInMonth[Month])
  {
    Day = 1;
    Month = static_cast<Byte>(Month + 1);
    if (Month == 13)
    {
      Month = 1;
      Year = static_cast<Integer>(Year + 1);
    }
  }
  if (Health > 139.0)
    Health = 139.0;
  SickCount = 0;
  for (I = 0; I <= 4; ++I)
    if ((PartyStatus[I] > 0) && (PartyStatus[I] < 0xFF))
    {
      PartyDays[I] = static_cast<Byte>(PartyDays[I] - 1);
      SickCount = static_cast<Byte>(SickCount + 1);
      if (PartyDays[I] < 1)
        PartyStatus[I] = 0;
    }
  if (RandomReal() < 0.5)
  {
    WeatherValue = static_cast<Integer>(GetTemperature() + RandomInt(41));
    WeatherChanged = Ord(RandomReal() < TempChangeProb());
    WeatherIndex = Trunc((WeatherValue + 10) / 20.0);
    WeatherValue = WeatherIndex;
  }
  WeatherFactor1 = 0.0;
  WeatherFactor2 = 0.0;
  if (WeatherChanged == 1)
  {
    FlagB = Ord(RandomReal() < 0.3);
    WeatherIndex = static_cast<Integer>(6 + FlagB * 2);
    WeatherFactor1 = FlagB * 0.6 + 0.2;
    if (WeatherValue < 2)
    {
      WeatherIndex = static_cast<Integer>(WeatherIndex + 1);
      WeatherFactor2 = 8.0 * WeatherFactor1;
      WeatherFactor1 = 0.0;
    }
  }
  if (WeatherValue < 3)
    TempFactor = 2 - WeatherValue;
  else
    TempFactor = WeatherValue - 3;
  RPart = (5 - WeatherValue - WeatherValue) - ClothingCount / static_cast<Real>(AliveCount());
  if (RPart < 0.0)
    RPart = 0.0;
  I = Ord(RPart > 0.5);
  if (FoodPounds > 0)
    RFood = Rations * 2;
  else
    RFood = 8.0;
  HealthFactor = 2 * (Pace + 1) * Flag + Ord(WeatherIndex > 5) + Ord(WeatherIndex > 7);
  RBase = HealthTrend * 0.5;
  if ((RPart > 0.5) || (FoodPounds == 0))
    RBase = HealthTrend + 0.8;
  HealthTrend = RBase;
  Health = 0.9 * Health + TempFactor + RPart + RFood + HealthFactor + HealthTrend + SickCount + HealthAdj;
  if (FoodPounds > NeededFood())
    FoodPounds = static_cast<Integer>(FoodPounds - NeededFood());
  else
    FoodPounds = 0;
  if (Health > 139.0)
    RandomIllness();
  RiverVariation = 0.9 * RiverVariation + WeatherFactor1;
  RiverLevel = 0.97 * RiverLevel + WeatherFactor2;
  if (RiverLevel > 0.0)
    if ((WeatherValue > 2) || (WeatherIndex == 8))
    {
      RiverVariation = RiverVariation + 0.5;
      if (RiverLevel > 5.0)
        RiverLevel = RiverLevel - 5.0;
      else
        RiverLevel = 0.0;
    }
  if (Health > 139.0)
    Health = 139.0;
  HealthAdj = 0;
}

// ---------------------------------------------------------------------------
// 0x10490: ShowLogo
// ---------------------------------------------------------------------------
void ShowLogo()
{
  LongInt EndPtr;
  TimerCounter = 0;
  render::present();
  umem::SetInterruptVector(0x1C, TimerVector);
  EndPtr = static_cast<LongInt>(TimerCounter + 100);
  do
  {
    if (render::quit)
      return;
  } while (!(KeyPressedRaw() || (TimerCounter >= EndPtr)));
  umem::SetInterruptVector(0x1C, OldTimerVector);
}

// ---------------------------------------------------------------------------
// 0x10490: ShutdownProgram
// ---------------------------------------------------------------------------
void ShutdownProgram()
{
  SavedExitProc = nullptr;
  render::shutdown();
  BannerImage = nullptr;
  UnloadFont();
  if (gExitCode != 0)
  {
    switch (gExitCode)
    {
      case 1:
        std::printf("No graphics hardware was detected.\n");
        std::printf("Your computer must have at least CGA\n");
        std::printf("graphics capability to run Oregon Trail.\n");
        break;
      case 2:
        std::printf("Unable to find necessary files.\n");
        std::printf("Please start the program from the\n");
        std::printf("Oregon Trail directory.\n");
        break;
      case 0xCB:
        std::printf("Not enough memory.\n");
        break;
      default:
        std::printf("Error: %d\n", gExitCode);
        std::printf("Please report this error to MECC.\n");
        break;
    }
  }
}

// ---------------------------------------------------------------------------
// 0x10490: InitializeProgram
// ---------------------------------------------------------------------------
void InitializeProgram()
{
  LongInt Mem;
  Word R;
  Word PadW;
  Char Ch;
  string PadS;
  String<79> Path;
  (void)PadW;
  (void)PadS;
  (void)Ch;

  // 0x10490: ReadJoyCalFile
  auto ReadJoyCalFile = [&]()
  {
    TJoyCalRecord Data;
    std::array<uint8_t, 9> Raw = savefmt::readJoycal("JOYCAL.REC");
    std::memcpy(&Data, Raw.data(), 9);
    JoyXMin = Data.XMin;
    JoyXMax = Data.XMax;
    JoyYMin = Data.YMin;
    JoyYMax = Data.YMax;
    JoystickSaved = Data.Flag;
  };

  Mem = 0x7FFFFFFF;
  if (Mem < 0x88B8)
  {
    std::printf("Your computer must have at least 512K memory to run Oregon Trail.\n");
    std::exit(0);
  }
  SavedExitProc = nullptr;
  // ExitProc := @ShutdownProgram;  (the C++ host owns process teardown)
  SoundKey = 0x13;
  InputResult = 4;
  SoundFlag = 1;
  GraphicsColourFlag = 1;
  // UImage.InitialiseGraphics (the host backend owns the display)
  graph::ClearDevice();
  LoadFont("BIT8X8.GFT");
  R = SetFontColors(3, 0);
  (void)R;
  if (GraphicsColourFlag != 0)
  {
    // SetRGBPalette(0, 0, 0, 0);
    R = 0;
    (void)R;
    LoadAndShowImage("LOGO.256", 0, 0);
    Path = "OTMCGA.PCL"; // UMem.ResolveFilePath('OTMCGA.PCL', '')
    while (Length(Path) == 0)
    {
      DrawResultPanel(0x2E, 0x50, 0x112, 0x8F);
      PascalText(0x3A, 0x5A, " Please insert The Oregon\\      Trail Disk 2.\\\\\\Press any key to continue.");
      Ch = static_cast<Char>(ReadKeyRaw());
      RestorePalette();
      Path = "OTMCGA.PCL";
    }
  }
  else
  {
    render::clear(0); // SetBkColor(0)
    R = 0;
    (void)R;
    LoadAndShowImage("LOGO.004", 0, 0);
  }
  LoadImage("banner.pcc", BannerImage);
  PanelActive = PanelDefaultOff;
  ReadHighScores();
  SettingsName = "global.pit";
  JoyXMin = 6;
  JoyXMax = 15;
  JoyYMin = 6;
  JoyYMax = 15;
  // ParamStr(1) <> 'nojoy' -- the C++ host supplies no Pascal argv here.
  ReadJoyCalFile();
  JoystickCalibrated = Ord(DetectJoystick());
  OldTimerVector = nullptr; // UMem.GetInterruptVector($1C, OldTimerVector)
  TimerVector = reinterpret_cast<Pointer>(&TimerISR);
}

} // namespace uui
