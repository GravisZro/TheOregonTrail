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
  UUI.PascalText(PositionedText.ScreenMargin, BaseY + 18, IntroText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.PascalText(PositionedText.ScreenMargin, BaseY + 28, RiversText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.PascalText(PositionedText.ScreenMargin, BaseY + 28, SuppliesText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.PascalText(PositionedText.ScreenMargin, BaseY + 28, DallesText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.PascalText(PositionedText.ScreenMargin, BaseY + 18, SurvivalText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.CenteredText(ControlSKey, UUI.ScreenCenterX, BaseY + 30);
  UUI.PascalText(PositionedText.ScreenMargin, BaseY + 48, ControlSText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.CenteredText(EscKey, UUI.ScreenCenterX, BaseY + 30);
  UUI.PascalText(PositionedText.ScreenMargin, BaseY + 48, EscText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.CenteredText(TeamHeader, UUI.ScreenCenterX, 70);
  UUI.CenteredText(TeamIntro, UUI.ScreenCenterX, 80);
  UUI.CenteredText(EdGratz, UUI.ScreenCenterX, 100);
  UUI.CenteredText(CharolynKapplinger, UUI.ScreenCenterX, 112);
  UUI.CenteredText(MarkPaquette, UUI.ScreenCenterX, 124);
  UUI.CenteredText(LarryPhenow, UUI.ScreenCenterX, 136);
  UUI.CenteredText(JulieRedland, UUI.ScreenCenterX, 148);
  UUI.WaitSpace;
  UUI.HideCursor;
end;

end.
