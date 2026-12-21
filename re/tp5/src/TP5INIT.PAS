program TP5Init;
{---------------------------------------------------------------------------
  TP 5.0 unit-initialisation model -- partial source reconstruction.

  TPC.EXE 5.0 (the command-line compiler/linker) is written in Turbo Pascal
  and was built with Turbo Pascal 3.0.  Evidence:

    * every procedure prologue is 55 8B EC (TP3 code generator); TP5 itself
      emits 55 89 E5,
    * the load image begins with the monolithic TP3 runtime startup
      (mov ax,DGROUP / mov ds,ax / cli / mov ss,ax / mov sp,...),
    * there are no compiler-generated unit-init calls at CS:0000.

  The same is true of the TP6 and TP7 TPC.EXE binaries, while their TURBO.EXE
  IDEs are self-hosted (55 89 E5 and a unit-init prologue).  So the source
  language is Turbo Pascal, in the TP3-compatible dialect used to bootstrap
  the command-line compiler.

  This program reconstructs the part of TPC.EXE that decides:

    * the unit code-segment layout (entry trampoline / $L object / init),
    * the TPU trailer "init record",
    * whether the linker emits a unit-init call, and what it targets.

  It is a functional reconstruction, not a byte-identical reimplementation.
  The expected values come from controlled TPU experiments documented in
  re/tp5/README.md.
---------------------------------------------------------------------------}

type
  TUnitKind = (ukPascal, ukExternal);

  TUnit = record
    Name: string[24];
    Kind: TUnitKind;
    HasInitSection: Boolean;    { source has a begin..end. section }
    InitBodyNonEmpty: Boolean;  { the begin..end. has statements }
    ProcCount: Integer;         { compiler-generated procedures }
    ExtCodeSize: Integer;       { bytes of $L object code }
    ExtHasInit: Boolean;        { the object exports a public INIT }
    ExtInitOfs: Integer;        { INIT offset inside the object code }
  end;

  TLayout = record
    EntrySize: Integer;         { compiler entry trampoline bytes }
    CodeSize: Integer;          { whole unit code segment }
    HasInitRecord: Boolean;     { TPU trailer carries an init record }
    InitEntry: LongInt;         { -1 = none }
    LinkerCallsInit: Boolean;
    Note: string[60];
  end;

{ The TPU trailer uses $FFFFFFFF as the "no init record" marker.  When a unit
  has an init section the marker is replaced by an init record whose first
  dword is the compiler entry size, followed by $0000000E and the $L object
  size (when present).  The linker then calls the object INIT symbol if the
  symbol table has one, otherwise offset 0 of the unit. }

procedure ComputeLayout(U: TUnit; var L: TLayout);
begin
  L.EntrySize := 0;
  L.CodeSize := 0;
  L.HasInitRecord := False;
  L.InitEntry := -1;
  L.LinkerCallsInit := False;
  L.Note := '';

  if U.Kind = ukExternal then
  begin
    if U.HasInitSection then
    begin
      { TP5.0 always emits its own 7-byte entry before the $L code when
        the unit has a begin..end. section.  The linker then calls the
        object's INIT symbol if present, else the entry at offset 0. }
      L.EntrySize := 7;
      L.CodeSize := 7 + U.ExtCodeSize;
      L.HasInitRecord := True;
      L.LinkerCallsInit := True;
      if U.ExtHasInit then
      begin
        L.InitEntry := 7 + U.ExtInitOfs;
        L.Note := 'entry trampoline + object INIT';
      end
      else
      begin
        L.InitEntry := 0;
        L.Note := 'entry trampoline only';
      end;
    end
    else
    begin
      { No begin..end.: the object code is the whole segment and the TPU
        trailer carries the $FFFFFFFF "no init record" marker, so the
        linker emits no unit-init call. }
      L.EntrySize := 0;
      L.CodeSize := U.ExtCodeSize;
      L.HasInitRecord := False;
      L.InitEntry := -1;
      L.Note := 'object code only; no init record';
    end;
  end
  else
  begin
    if U.HasInitSection then
    begin
      { Compiler-generated unit.  The code-size formula below is empirical:
        it reproduces E0/E1/E2/E4 exactly.  The entry/init split is not
        modelled byte-for-byte, only the linker-visible record and target. }
      L.EntrySize := 7;
      L.CodeSize := 7 + 14 * U.ProcCount;
      if U.InitBodyNonEmpty then
        L.CodeSize := L.CodeSize + 4;
      L.HasInitRecord := True;
      L.InitEntry := 0;
      L.LinkerCallsInit := True;
      L.Note := 'compiler entry at 0';
    end
    else
    begin
      L.EntrySize := 0;
      L.CodeSize := 14 * U.ProcCount;
      L.HasInitRecord := False;
      L.InitEntry := -1;
      L.Note := 'no init section';
    end;
  end;
end;

{ Desired layout for the original ULICENSE TPU: the object code is the whole
  segment (no compiler trampoline) but the init record is present and points
  at the object's INIT symbol.  TP 5.0 cannot emit this from source; a patched
  compiler or a TPU post-process must. }
procedure ComputePatched(U: TUnit; var L: TLayout);
begin
  ComputeLayout(U, L);
  L.EntrySize := 0;
  L.CodeSize := U.ExtCodeSize;
  L.HasInitRecord := True;
  L.InitEntry := U.ExtInitOfs;
  L.LinkerCallsInit := True;
  L.Note := 'patched: init record, object INIT entry';
end;

procedure RunCase(Name: string; U: TUnit;
                  ExpCode: Integer; ExpEntry: LongInt;
                  ExpCall, ExpRecord: Boolean; Patched: Boolean);
var
  L: TLayout;
  Ok: Boolean;
begin
  if Patched then ComputePatched(U, L) else ComputeLayout(U, L);
  Ok := (ExpCode < 0) or (L.CodeSize = ExpCode);
  Ok := Ok and (L.InitEntry = ExpEntry) and
        (L.LinkerCallsInit = ExpCall) and (L.HasInitRecord = ExpRecord);

  Write(Name:22, ' code=', L.CodeSize:5, ' entry=');
  if L.InitEntry < 0 then Write('none') else Write(L.InitEntry);
  Write(' record=', L.HasInitRecord, ' call=', L.LinkerCallsInit);
  if Ok then Writeln('  PASS') else Writeln('  FAIL');
  if not Ok then
    Writeln('   expected code=', ExpCode, ' entry=', ExpEntry,
            ' record=', ExpRecord, ' call=', ExpCall);
  Writeln('   ', L.Note);
end;

var
  U: TUnit;

begin
  Writeln('TP 5.0 unit-init model (Turbo Pascal reconstruction)');
  Writeln('====================================================');
  Writeln;

  { Compiler-generated units (E0/E1/E2/E3/E4). }
  U.Name := 'E0 empty+init'; U.Kind := ukPascal;
  U.HasInitSection := True; U.InitBodyNonEmpty := False; U.ProcCount := 0;
  RunCase(U.Name, U, 7, 0, True, True, False);

  U.Name := 'E1 proc+init'; U.Kind := ukPascal;
  U.HasInitSection := True; U.InitBodyNonEmpty := False; U.ProcCount := 1;
  RunCase(U.Name, U, -1, 0, True, True, False);  { observed 21 }

  U.Name := 'E2 2proc+init'; U.Kind := ukPascal;
  U.HasInitSection := True; U.InitBodyNonEmpty := False; U.ProcCount := 2;
  RunCase(U.Name, U, -1, 0, True, True, False);  { observed 35 }

  U.Name := 'E4 proc+body'; U.Kind := ukPascal;
  U.HasInitSection := True; U.InitBodyNonEmpty := True; U.ProcCount := 1;
  RunCase(U.Name, U, -1, 0, True, True, False);  { observed 25 }

  { External $L units (ULICENSE experiments). }
  U.Name := 'glob4 ext+init'; U.Kind := ukExternal;
  U.HasInitSection := True; U.ProcCount := 0;
  U.ExtCodeSize := $9E5; U.ExtHasInit := False; U.ExtInitOfs := 0;
  RunCase(U.Name, U, $9EC, 0, True, True, False);

  U.Name := 'f1 ext+init+INIT'; U.Kind := ukExternal;
  U.HasInitSection := True; U.ProcCount := 0;
  U.ExtCodeSize := $9EC; U.ExtHasInit := True; U.ExtInitOfs := $9E5;
  RunCase(U.Name, U, $9F3, $9EC, True, True, False);

  U.Name := 'f4 ext no-init'; U.Kind := ukExternal;
  U.HasInitSection := False; U.ProcCount := 0;
  U.ExtCodeSize := $9EC; U.ExtHasInit := True; U.ExtInitOfs := $9E5;
  RunCase(U.Name, U, $9EC, -1, False, False, False);

  { The original ULICENSE TPU: code 0x9EC, init entry 0x9E5, linker call.
    This is what a patched compiler must produce. }
  U.Name := 'ORIGINAL (patched)'; U.Kind := ukExternal;
  U.HasInitSection := False; U.ProcCount := 0;
  U.ExtCodeSize := $9EC; U.ExtHasInit := True; U.ExtInitOfs := $9E5;
  RunCase(U.Name, U, $9EC, $9E5, True, True, True);

  Writeln;
  Writeln('Conclusion');
  Writeln('----------');
  Writeln('TP 5.0 couples the init record to the 7-byte compiler entry.');
  Writeln('A begin..end. adds the entry (f1); omitting it drops the record');
  Writeln('(f4).  The original ULICENSE segment has the object code at 0,');
  Writeln('no entry trampoline, an init record, and the call target at the');
  Writeln('object INIT (0x9E5).  No TP 5.0 source construct produces that');
  Writeln('combination, so the original build used a patched compiler or a');
  Writeln('TPU post-process.  The validated fallback is the post-link');
  Writeln('12-byte OREGONTRAIL call/prologue swap.');
end.
