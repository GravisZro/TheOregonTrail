{$I ver.inc}
program OregonTrail;

{ Keep enough TP heap for image buffers while leaving DOS-conventional memory
  free for UFONT's file/font allocations (the default 640K heap request makes
  DOS hand the entire arena to the program, so INT 21h/AH=48h fails). }
{$M 40000,0,45000}

{ Reconstructed from image module 0x00000 (main menu and top-level loop).
  Original module entry is 0x00000:0x010a. }

uses
  Crt, Graph, UMem, UPCX, UFont, UInit, UUI, UImage, UOptions, USetup, USave, ULearn, UMgmt, UArrival, UHunt, URiver,
  UTravel;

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

type
  TLocGlobals = packed record
    X: Word;
    Y: Word;
    Prompt: string[21];
    Pad: Word;
    SecondMargin: Word;
    HeaderTop: Word;
    ScreenMargin: Word;
  end;

var
  { Shared data-segment state used by this module. }
  LocGlobalsVar: TLocGlobals absolute UPCX.PcxLocGlobals;
  SoundEnabled: Boolean absolute UInit.SoundFlag;
  EscapeCount: Word absolute UInit.EscCount;
  Answer: string absolute UInit.Answer;
  QuitRequested: Byte absolute UInit.QuitRequested;
  Choice: Word absolute UInit.SavedY;
  StatusText: string[12] absolute UInit.SettingsName;
  CursorX: Word absolute UInit.CursorX;
  CursorY: Word absolute UInit.CursorY;
  EndCursorX: Word absolute UInit.EditCursorX;
  EndCursorY: Word absolute UInit.PrevCursorY;
  WaitAbortFlag: Byte absolute UInit.AbortFlag;
  Flag1587: Byte absolute UInit.WinFlag;

begin
  UUI.InitializeProgram;
  UUI.ShowLogo;
  repeat
    QuitRequested := 0;
    EscapeCount := 0;

    UUI.DrawMainMenu;
    UUI.SetTextMode(1);
    UUI.PascalText(LocGlobalsVar.ScreenMargin, $3F, MainMenuText);
    if SoundEnabled then
      UUI.PascalTextXY(EndCursorX, EndCursorY, SoundOffText)
    else
      UUI.PascalTextXY(EndCursorX, EndCursorY, SoundOnText);
    UUI.PascalText(CursorX, CursorY, MenuFooter + LocGlobalsVar.Prompt);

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
            UUI.PascalText(LocGlobalsVar.ScreenMargin, $50, SoundPrefix + StatusText);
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
