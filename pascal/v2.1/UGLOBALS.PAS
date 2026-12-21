unit UGlobals;

{ Canonical shared game data-segment variables for the v2.1 layout.
  Hand-migrated from the original DS image (data segment at 0x23480).
  The initialized game data now lives in UPCX.CDATA slices; this unit holds
  the mutable BSS globals only. }

interface

type
  TStr12 = string[12];

var
  G_1572: array[0..3] of Byte;
  G_1576: array[0..3] of Byte;
  G_157A: array[0..3] of Byte;
  G_157E: array[0..3] of Byte;
  G_1582: array[0..0] of Byte;
  G_1583: array[0..0] of Byte;
  G_1584: array[0..1] of Byte;
  Pad1588: array[0..1] of Byte;
  G_1588: array[0..1] of Byte;
  Pad158C: array[0..1] of Byte;
  G_158C: array[0..255] of Byte;
  G_168C: array[0..1] of Byte;
  G_168E: array[0..3] of Byte;
  G_1692: array[0..0] of Byte;
  G_1693: array[0..0] of Byte;
  Pad16AA: array[0..21] of Byte;
  G_16AA: array[0..3] of Byte;
  G_16AE: array[0..3] of Byte;
  G_16B2: array[0..3] of Byte;
  G_16B6: array[0..1] of Byte;
  G_16B8: array[0..1] of Byte;
  G_16BA: array[0..1] of Byte;
  G_16BC: array[0..1] of Byte;
  G_16BE: array[0..0] of Byte;
  G_16BF: array[0..0] of Byte;
  G_16C0: array[0..0] of Byte;
  Pad16C2: array[0..0] of Byte;
  G_16C2: array[0..1] of Byte;
  G_16C4: array[0..1] of Byte;
  G_16C6: array[0..0] of Byte;
  Pad16C8: array[0..0] of Byte;
  G_16C8: array[0..1] of Byte;
  Pad16CC: array[0..1] of Byte;
  G_16CC: array[0..12] of Byte;
  Pad16D9: array[0..0] of Byte;
  G_16DA: array[0..255] of Byte;
  G_17DA: array[0..3] of Byte;
  G_17DE: array[0..1] of Byte;
  G_17E0: array[0..3] of Byte;
  G_17E4: array[0..1] of Byte;
  Pad17E8: array[0..1] of Byte;
  G_17E8: array[0..1] of Byte;
  G_17EA: array[0..1] of Byte;
  G_17EC: array[0..0] of Byte;
  Pad17EE: array[0..0] of Byte;
  G_17EE: array[0..1] of Byte;
  G_17F0: array[0..1] of Byte;
  G_17F2: array[0..1] of Byte;
  G_17F4: array[0..1] of Byte;
  G_17F6: array[0..1] of Byte;
  G_17F8: array[0..1] of Byte;
  G_17FA: array[0..0] of Byte;
  G_17FB: array[0..0] of Byte;
  Pad17FD: array[0..0] of Byte;
  G_17FD: array[0..0] of Byte;
  G_17FE: array[0..54] of Byte;
  G_1835: array[0..0] of Byte;
  G_1836: array[0..0] of Byte;
  G_1837: array[0..0] of Byte;
  G_1837_hi: array[0..0] of Byte;
  G_1839: array[0..0] of Byte;
  G_1839_hi: array[0..4] of Byte;
  G_183F: array[0..0] of Byte;
  G_183F_hi: array[0..0] of Byte;
  G_1841: array[0..0] of Byte;
  G_1842: array[0..1] of Byte;
  G_1844: array[0..0] of Byte;
  G_1845: array[0..0] of Byte;
  G_1846: array[0..0] of Byte;
  G_1847: array[0..0] of Byte;
  G_1847_hi: array[0..4] of Byte;
  G_184D: array[0..0] of Byte;
  G_184D_hi: array[0..4] of Byte;
  G_1853: array[0..0] of Byte;
  G_1853_hi: array[0..3] of Byte;
  G_1858: array[0..4] of Byte;
  G_185D: array[0..0] of Byte;
  G_185E: array[0..0] of Byte;
  G_185F: array[0..0] of Byte;
  G_185F_hi: array[0..0] of Byte;
  G_1861: array[0..0] of Byte;
  G_1861_hi: array[0..4] of Byte;
  G_1867: array[0..0] of Byte;
  G_1867_hi: array[0..4] of Byte;
  G_186D: array[0..0] of Byte;
  G_186D_hi: array[0..16] of Byte;
  G_187F: array[0..0] of Byte;
  G_1880: array[0..1] of Byte;
  G_1882: array[0..1] of Byte;
  G_1884: array[0..0] of Byte;
  G_1885: array[0..0] of Byte;
  G_1886: array[0..5] of Byte;
  G_188C: array[0..0] of Byte;
  G_188D: array[0..0] of Byte;
  G_188E: array[0..89] of Byte;
  G_18E8: array[0..179] of Byte;
  G_199C: array[0..0] of Byte;
  G_199D: array[0..0] of Byte;
  G_199E: array[0..0] of Byte;
  G_199F: array[0..0] of Byte;
  G_19A0: array[0..0] of Byte;
  Pad19A2: array[0..0] of Byte;
  G_19A2: array[0..1] of Byte;
  G_19A4: array[0..1] of Byte;
  G_19A6: array[0..1] of Byte;
  G_19A8: array[0..5] of Byte;
  G_19AE: array[0..5] of Byte;
  G_19B4: array[0..1] of Byte;
  G_19B6: array[0..54] of Byte;
  Pad19EE: array[0..0] of Byte;
  G_19EE: array[0..1] of Byte;
  G_19F0: array[0..0] of Byte;
  Pad19F2: array[0..0] of Byte;
  G_19F2: array[0..10] of Byte;
  G_19FD: array[0..0] of Byte;
  G_19FE: array[0..0] of Byte;
  G_19FF: array[0..0] of Byte;
  Pad1A06: array[0..5] of Byte;
  G_1A06: array[0..1] of Byte;
  G_1A08: array[0..1] of Byte;
  G_1A0A: array[0..0] of Byte;
  Pad1A0C: array[0..0] of Byte;
  G_1A0C: array[0..1] of Byte;
  G_1A0E: array[0..0] of Byte;
  Pad1A10: array[0..0] of Byte;
  G_1A10: array[0..1] of Byte;
  G_1A12: array[0..253] of Byte;
  G_1B10: array[0..1] of Byte;
  G_1B12: array[0..1] of Byte;

implementation

end.
