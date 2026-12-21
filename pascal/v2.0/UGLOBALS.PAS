unit UGlobals;
{$A-}

{ Canonical shared game data-segment variables reconstructed from the
  original binary DS layout.  Each offset matches the original DS address;
  unit variables are declared as absolute aliases to these canonical store
  locations so all modules share the same mutable global state. }

interface

type
  TStr12 = string[12];

var
  G_1400: array[0..3] of Byte;
  G_1404: array[0..3] of Byte;
  G_1408: array[0..3] of Byte;
  G_140C: array[0..3] of Byte;
  G_1410: array[0..0] of Byte;
  G_1411: array[0..0] of Byte;
  G_1412: array[0..1] of Byte;
  Pad_1414: array[0..1] of Byte;
  G_1416: array[0..1] of Byte;
  Pad_1418: array[0..1] of Byte;
  G_141A: array[0..255] of Byte;
  G_151A: array[0..1] of Byte;
  G_151C: array[0..3] of Byte;
  G_1520: array[0..0] of Byte;
  Pad_1521: array[0..20] of Byte;
  G_1536: array[0..3] of Byte;
  G_153A: array[0..3] of Byte;
  G_153E: array[0..3] of Byte;
  G_1542: array[0..1] of Byte;
  G_1544: array[0..1] of Byte;
  G_1546: array[0..1] of Byte;
  G_1548: array[0..1] of Byte;
  G_154A: array[0..0] of Byte;
  G_154B: array[0..0] of Byte;
  G_154C: array[0..0] of Byte;
  Pad_154D: array[0..0] of Byte;
  G_154E: array[0..1] of Byte;
  G_1550: array[0..1] of Byte;
  G_1552: array[0..0] of Byte;
  Pad_1553: array[0..0] of Byte;
  G_1554: array[0..1] of Byte;
  Pad_1556: array[0..1] of Byte;
  G_1558: array[0..12] of Byte;
  Pad_1565: array[0..0] of Byte;
  G_1566: array[0..3] of Byte;
  G_156A: array[0..1] of Byte;
  G_156C: array[0..3] of Byte;
  G_1570: array[0..1] of Byte;
  Pad_1572: array[0..1] of Byte;
  G_1574: array[0..1] of Byte;
  G_1576: array[0..1] of Byte;
  G_1578: array[0..0] of Byte;
  Pad_1579: array[0..0] of Byte;
  G_157A: array[0..1] of Byte;
  G_157C: array[0..1] of Byte;
  G_157E: array[0..1] of Byte;
  G_1580: array[0..1] of Byte;
  G_1582: array[0..1] of Byte;
  G_1584: array[0..1] of Byte;
  G_1586: array[0..0] of Byte;
  G_1587: array[0..0] of Byte;
  G_1588: array[0..0] of Byte;
  G_1589: array[0..0] of Byte;
  G_1589_hi: array[0..53] of Byte;
  G_15C0: array[0..0] of Byte;
  G_15C1: array[0..0] of Byte;
  G_15C2: array[0..1] of Byte;
  G_15C4: array[0..5] of Byte;
  G_15CA: array[0..1] of Byte;
  G_15CC: array[0..0] of Byte;
  G_15CD: array[0..0] of Byte;
  G_15CD_hi: array[0..0] of Byte;
  G_15CF: array[0..0] of Byte;
  G_15D0: array[0..0] of Byte;
  G_15D1: array[0..0] of Byte;
  G_15D2: array[0..5] of Byte;
  G_15D8: array[0..5] of Byte;
  G_15DE: array[0..4] of Byte;
  G_15E3: array[0..0] of Byte;
  G_15E3_hi: array[0..3] of Byte;
  G_15E8: array[0..0] of Byte;
  G_15E9: array[0..0] of Byte;
  G_15EA: array[0..1] of Byte;
  G_15EC: array[0..5] of Byte;
  G_15F2: array[0..5] of Byte;
  G_15F8: array[0..17] of Byte;
  G_160A: array[0..0] of Byte;
  G_160B: array[0..0] of Byte;
  G_160B_hi: array[0..0] of Byte;
  G_160D: array[0..0] of Byte;
  G_160D_hi: array[0..0] of Byte;
  G_160F: array[0..0] of Byte;
  G_1610: array[0..0] of Byte;
  G_1611: array[0..0] of Byte;
  G_1611_hi: array[0..4] of Byte;
  G_1617: array[0..0] of Byte;
  G_1618: array[0..0] of Byte;
  Pad_1619: array[0..0] of Byte;
  G_161A: array[0..89] of Byte;
  G_1674: array[0..179] of Byte;
  G_1728: array[0..0] of Byte;
  G_1729: array[0..0] of Byte;
  G_172A: array[0..0] of Byte;
  G_172B: array[0..0] of Byte;
  G_172C: array[0..0] of Byte;
  Pad_172D: array[0..0] of Byte;
  G_172E: array[0..1] of Byte;
  G_1730: array[0..1] of Byte;
  G_1732: array[0..1] of Byte;
  G_1734: array[0..5] of Byte;
  G_173A: array[0..5] of Byte;
  G_1740: array[0..1] of Byte;
  G_1742: array[0..54] of Byte;
  Pad_1779: array[0..0] of Byte;
  G_177A: array[0..1] of Byte;
  G_177C: array[0..0] of Byte;
  Pad_177D: array[0..0] of Byte;
  G_177E: array[0..10] of Byte;
  G_1789: array[0..0] of Byte;
  G_178A: array[0..0] of Byte;
  G_178B: array[0..0] of Byte;
  Pad_178C: array[0..5] of Byte;
  G_1792: array[0..1] of Byte;
  G_1794: array[0..1] of Byte;
  G_1796: array[0..0] of Byte;
  Pad_1797: array[0..0] of Byte;
  G_1798: array[0..1] of Byte;
  G_179A: array[0..0] of Byte;
  Pad_179B: array[0..0] of Byte;
  G_179C: array[0..255] of Byte;
  G_189C: array[0..1] of Byte;

implementation

end.
