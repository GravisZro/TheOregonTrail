program OregonTrail;

{ Keep enough TP heap for image buffers while leaving DOS-conventional memory
  free for UFONT's file/font allocations (the default 640K heap request makes
  DOS hand the entire arena to the program, so INT 21h/AH=48h fails). }
{$M 65520,0,163840}

{ Reconstructed from image module 0x00000 (main menu and top-level loop).
  Original module entry is 0x00000:0x010a. }

uses
  Crt, Graph, UMem, UPCX, UFont, UD16, UD15, UD14, UD13, UD12, UD11, UD10, UD09, UD08, UD07, UD06, UD05, UD04, UD03,
  UD02, UD01, UD00, UUI, UImage, UOptions, USetup, USave, ULearn, UMgmt, UArrival, UHunt, URiver, UTravel, UGlobals;

const
  MainMenuText =
    'You may:\\  1. Travel the trail\  2. Learn about the trail\' +
    '  3. See the Oregon Top Ten\  4. Turn sound ';
  SoundOffText = 'off';
  SoundOnText = 'on';
  MenuFooter = '  5. Choose Management Options\  6. End\\';
  ChoiceChars = '1-6';
  TurnedOnText = 'on.';
  TurnedOffText = 'off.';
  SoundPrefix = 'The sound is now turned ';
  SoundHelp =
    'You may turn the sound on or\off during the program by\' +
    'pressing Control-S.';

var
  { Shared data-segment state used by this module. }
  LocationPrompt: string absolute UPCX.G_0684;
  ScreenMargin: Word absolute UPCX.G_06A0;
  SoundEnabled: Boolean absolute UD00.D_G_1410;
  EscapeCount: Word absolute UD00.D_G_1412;
  Answer: string absolute UD02.D_G_141A;
  QuitRequested: Byte absolute UD02.D_G_1520;
  Choice: Word absolute UD05.D_G_1554;
  StatusText: string[12] absolute UD06.D_G_1558;
  CursorX: Word absolute UD09.D_G_157A;
  CursorY: Word absolute UD09.D_G_157C;
  EndCursorX: Word absolute UD09.D_G_157E;
  EndCursorY: Word absolute UD09.D_G_1580;
  WaitAbortFlag: Byte absolute UD09.D_G_1586;
  Flag1587: Byte absolute UD09.D_G_1587;

begin
  UUI.InitializeProgram;
  UUI.ShowLogo;
  repeat
    QuitRequested := 0;
    EscapeCount := 0;

    UUI.DrawMainMenu;
    UUI.SetTextMode(1);
    UUI.PascalText(ScreenMargin, $3F, MainMenuText);
    if SoundEnabled then
      UUI.PascalTextXY(EndCursorX, EndCursorY, SoundOffText)
    else
      UUI.PascalTextXY(EndCursorX, EndCursorY, SoundOnText);
    UUI.PascalText(CursorX, CursorY, MenuFooter + LocationPrompt);

    GotoXY($1A, $13);
    UUI.ReadInput(1, 1, ChoiceChars, Answer);
    if Length(Answer) > 0 then
      Choice := UUI.ParseChoice(Answer)
    else
      Choice := 10;
    if (Choice = 1) or (Choice = 2) or (Choice = 4) then
      UUI.HideCursor;

    if QuitRequested = 0 then
    begin
      case Choice of
        1:
          begin
            StartNewTravel;
            if QuitRequested = 0 then
            begin
              TravelTheTrail;
              if QuitRequested <> 0 then
                if (WaitAbortFlag = 0) and (Flag1587 = 0) then
                begin
                  QuitRequested := 0;
                  SaveGame;
                end;
            end;
          end;
        2: LearnAboutTrail;
        3: ShowTopTenScreen;
        4:
          begin
            SoundEnabled := not SoundEnabled;
            if SoundEnabled then
              StatusText := TurnedOnText
            else
              StatusText := TurnedOffText;
            UUI.PascalText(ScreenMargin, $50, SoundPrefix + StatusText);
            UUI.PascalText(CursorX, CursorY + 9, SoundHelp);
            UUI.WaitSpace;
            UUI.HideCursor;
          end;
        5: ManagementOptions;
      end;
    end;
  until Choice = 6;

  UUI.ShutdownProgram;
end.
