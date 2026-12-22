unit UIMAGE;

{ Bootstrap stub for the UUI/UIMAGE two-pass build.  build.bat compiles this
  in place of UIMAGE.PAS so UUI can be compiled first, then restores the real
  UIMAGE.PAS.  The interface must stay identical to UIMAGE.PAS. }

interface

type
  TClipRect = record
    case Integer of
      0: (A, B, C, D: Integer);
      1: (X, Y, W, H: Integer);
  end;

procedure InitialiseGraphics;
procedure LoadAndShowImage(FileName: string; X, Y: Integer);
procedure LoadImage(FileName: string; var ImageData: Pointer);
procedure DrawImage(ImageData: Pointer; var ClipRect: TClipRect; X, Y: Integer);
procedure FreeImage(ImageData: Pointer);

implementation

procedure InitialiseGraphics; begin end;
procedure LoadAndShowImage(FileName: string; X, Y: Integer); begin end;
procedure LoadImage(FileName: string; var ImageData: Pointer); begin end;
procedure DrawImage(ImageData: Pointer; var ClipRect: TClipRect; X, Y: Integer); begin end;
procedure FreeImage(ImageData: Pointer); begin end;

end.
