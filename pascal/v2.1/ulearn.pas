{$I ver.inc}
unit ULEARN;

{ Reconstructed from image module 0x0C6B0 (function at 0x051B).
  "Learn about the trail" text pages shown from the options screen. }

interface
procedure LearnAboutTrail;

implementation

uses UPCX, UInit, UUI;

{$I ulrndat.inc}

procedure LearnAboutTrail;
var
  Spare1, Spare2: Word;
begin
  UUI.PascalText(LocGlobalsVar.ScreenMargin, BaseY + 18, IntroText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.PascalText(LocGlobalsVar.ScreenMargin, BaseY + 28, RiversText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.PascalText(LocGlobalsVar.ScreenMargin, BaseY + 28, SuppliesText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.PascalText(LocGlobalsVar.ScreenMargin, BaseY + 28, DallesText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.PascalText(LocGlobalsVar.ScreenMargin, BaseY + 18, SurvivalText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.CenteredText(ControlSKey, 160, BaseY + 30);
  UUI.PascalText(LocGlobalsVar.ScreenMargin, BaseY + 48, ControlSText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.CenteredText(EscKey, 160, BaseY + 30);
  UUI.PascalText(LocGlobalsVar.ScreenMargin, BaseY + 48, EscText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.CenteredText(TeamHeader, 160, 70);
  UUI.CenteredText(TeamIntro, 160, 80);
  UUI.CenteredText(EdGratz, 160, 100);
  UUI.CenteredText(CharolynKapplinger, 160, 112);
  UUI.CenteredText(MarkPaquette, 160, 124);
  UUI.CenteredText(LarryPhenow, 160, 136);
  UUI.CenteredText(JulieRedland, 160, 148);
  UUI.WaitSpace;
  UUI.HideCursor;
end;

end.
