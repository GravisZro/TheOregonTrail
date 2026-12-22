unit UHUNTD;

{ Data-only companion to UHUNT.  The four image pointers live here so the
  linker can place UHUNT's data block first without moving UHUNT's code
  segment.  UHUNT (the code unit) uses this unit. }

interface

var
  HunterImage: Pointer;
  TerrainImage: Pointer;
  AnimalsImage: Pointer;
  SuppliesImage: Pointer;

implementation

end.
