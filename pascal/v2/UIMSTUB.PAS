unit UIMAGE;
interface
procedure InitialiseGraphics;
procedure LoadAndShowImage(FileName: string; X, Y: Integer);
procedure LoadImage(FileName: string; var ImageData: Pointer);
procedure DrawImage(ImageData: Pointer; var ClipRect; X, Y: Integer);
procedure FreeImage(ImageData: Pointer);
type
  TClipRect = record
    A, B, C, D: Integer;
  end;
  TFrameRect = record
    X, Y, W, H: Integer;
  end;

const
  ImageRects: array[0..5] of TClipRect = (
    (A: 200; B: 0; C: 48; D: 109),   { DS:0x0da8 }
    (A: 109; B: 0; C: 71; D: 49),    { DS:0x0db0 }
    (A: 0; B: 49; C: 60; D: 36),     { DS:0x0db8 }
    (A: 67; B: 51; C: 79; D: 41),    { DS:0x0dc0 }
    (A: 59; B: 0; C: 45; D: 44),     { DS:0x0dc8 }
    (A: 0; B: 0; C: 53; D: 32)       { DS:0x0dd0 }
  );

  SceneRects: array[0..16] of TClipRect = (
    (A: 0; B: 0; C: 53; D: 32),
    (A: 0; B: 0; C: 319; D: 19),
    (A: 0; B: 24; C: 319; D: 21),
    (A: 0; B: 51; C: 56; D: 22),
    (A: 60; B: 53; C: 48; D: 17),
    (A: 112; B: 53; C: 48; D: 20),
    (A: 160; B: 53; C: 52; D: 19),
    (A: 216; B: 51; C: 80; D: 21),
    (A: 0; B: 82; C: 48; D: 19),
    (A: 51; B: 84; C: 28; D: 20),
    (A: 84; B: 83; C: 64; D: 21),
    (A: 162; B: 85; C: 60; D: 17),
    (A: 0; B: 114; C: 40; D: 13),
    (A: 52; B: 116; C: 44; D: 13),
    (A: 110; B: 110; C: 44; D: 15),
    (A: 164; B: 112; C: 54; D: 13),
    (A: 220; B: 108; C: 84; D: 20)
  );

  AllRects: array[0..3] of TClipRect = (
    (A: 109; B: 0; C: 71; D: 49),
    (A: 0; B: 49; C: 60; D: 36),
    (A: 67; B: 51; C: 79; D: 41),
    (A: 59; B: 0; C: 45; D: 44)
  );

  SmallRects: array[0..10] of TClipRect = (
    (A: 88; B: 0; C: 80; D: 31),
    (A: 0; B: 0; C: 80; D: 31),
    (A: 176; B: 0; C: 80; D: 31),
    (A: 0; B: 35; C: 80; D: 34),
    (A: 88; B: 37; C: 88; D: 31),
    (A: 0; B: 0; C: 28; D: 18),
    (A: 80; B: 2; C: 36; D: 16),
    (A: 36; B: 0; C: 36; D: 16),
    (A: 124; B: 3; C: 40; D: 17),
    (A: 172; B: 3; C: 40; D: 17),
    (A: 224; B: 3; C: 16; D: 22)
  );

  SuppliesRect: TFrameRect = (X: 67; Y: 51; W: 79; H: 41);

  TradeRect1: TClipRect = (A: 0; B: 0; C: 53; D: 32);
  TradeRect2: TClipRect = (A: 59; B: 0; C: 45; D: 44);
  TradeRect3: TClipRect = (A: 109; B: 0; C: 71; D: 49);
  TradeRect4: TClipRect = (A: 67; B: 51; C: 79; D: 41);
  BasePrices: array[0..6] of Real = (20.0, 10.0, 2.0, 10.0, 10.0, 10.0, 0.2);

implementation
procedure InitialiseGraphics; begin end;
procedure LoadAndShowImage(FileName: string; X, Y: Integer); begin end;
procedure LoadImage(FileName: string; var ImageData: Pointer); begin end;
procedure DrawImage(ImageData: Pointer; var ClipRect; X, Y: Integer); begin end;
procedure FreeImage(ImageData: Pointer); begin end;
end.
