program OregonTrail;

{ Top-level program reconstructed from image module 0x00000 (main menu and
  unit initialization sequence).  Original module entry is 0x00000:0x010a. }

uses
  Crt, Graph, UMem, UPCX, UFont, UImage, UUI, UOptions, USetup,
  USave, ULearn, UMgmt, UArrival, UHunt, URiver, UTravel;

const
  { Pascal string literals emitted at image offsets 0x0000..0x0109. }
  MainMenuText =
    'You may:\\  1. Travel the trail\  2. Learn about the trail\' +
    '  3. See the Oregon Top Ten\  4. Turn sound ';
  SoundOffText = 'off';
  SoundOnText  = 'on';
  MenuFooter =
    '  5. Choose Management Options\  6. End\\';
  ChoiceChars = '1-6';
  TurnedOnText = 'on.';
  TurnedOffText = 'off.';
  SoundPrefix = 'The sound is now turned ';
  SoundHelp =
    'You may turn the sound on or\off during the program by\' +
    'pressing Control-S.';

var
  Choice: Word;                          { DS:0x1554 }

{ 0x00000:0x010a..0x0122: System/unit initialization calls are emitted by
  the compiler for Crt, Graph, UPCX and UFont. }

begin
  UUI.InitializeProgram;                 { 0x10490:0x45ce }
  UUI.ShowLogo;                          { 0x10490:0x418c }

  GameQuitFlag := False;                 { DS:0x1520 := 0 }
  Choice := 0;                           { DS:0x1412 := 0 }

  repeat
    UUI.DrawMainMenu;                    { 0x10490:0x2be1 }
    UUI.SetTextMode(1);                  { 0x10490:0x0e7c(1) }

    UUI.PascalText(63, 0, MainMenuText); { 0x10490:0x1855 }
    if UUI.SoundFlag <> 0 then           { DS:0x1410 }
      UUI.TextAtSaved(SoundOffText)
    else
      UUI.TextAtSaved(SoundOnText);

    { Build the footer/status string into the main stack buffer and draw it
      at the saved cursor. }
    UUI.BuildFooter(DSWord[$06a0], MainMenuText);
    UUI.PascalText(0, 0, MenuFooter);
    UUI.PromptChoice(19, 26);            { Crt GotoXY at 0x20420:0x0215 }

    UUI.ReadMenuLine(ChoiceChars, Choice); { 0x10490:0x0c12 / 0x180b }
    if Choice = 0 then
      Choice := 10;

    if (Choice = 1) or (Choice = 2) or (Choice = 4) then
      UUI.HideCursor;                    { 0x10490:0x1e43 }

    if GameQuitFlag then
      Break;

    case Choice of
      1: begin
           StartNewTravel;
           if GameQuitFlag then
             Break;
         end;
      2: LearnAboutTrail;
      3: ShowTopTen(False, True);
      4: begin
           if UUI.SoundFlag <> 0 then
             UUI.SoundFlag := 0
           else
             UUI.SoundFlag := 1;
           if UUI.SoundFlag <> 0 then
             UUI.FormatString(TurnedOnText)
           else
             UUI.FormatString(TurnedOffText);
           UUI.PascalText(0, 0, SoundPrefix);
           UUI.PascalText(0, 0, SoundHelp);
           UUI.WaitSpace;
           UUI.HideCursor;
         end;
      5: ManagementOptions;
    end;
  until Choice = 6;

  UUI.ShutdownProgram;                   { 0x10490:0x42fb }
end.
