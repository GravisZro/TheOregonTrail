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
  UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, BaseY + $12, IntroText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, BaseY + $1C, RiversText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, BaseY + $1C, SuppliesText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, BaseY + $1C, DallesText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, BaseY + $12, SurvivalText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.CenteredText(ControlSKey, $A0, BaseY + $1E);
  UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, BaseY + $30, ControlSText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.CenteredText(EscKey, $A0, BaseY + $1E);
  UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, BaseY + $30, EscText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.CenteredText(TeamHeader, $A0, $46);
  UUI.CenteredText(TeamIntro, $A0, $50);
  UUI.CenteredText(EdGratz, $A0, $64);
  UUI.CenteredText(CharolynKapplinger, $A0, $70);
  UUI.CenteredText(MarkPaquette, $A0, $7C);
  UUI.CenteredText(LarryPhenow, $A0, $88);
  UUI.CenteredText(JulieRedland, $A0, $94);
  UUI.WaitSpace;
  UUI.HideCursor;
end;

end.
