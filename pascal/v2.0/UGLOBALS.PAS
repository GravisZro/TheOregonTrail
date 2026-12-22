unit UGlobals;
{$A-}

{ Canonical shared game data-segment variables reconstructed from the
  original binary DS layout.  Each offset matches the original DS address;
  unit variables are declared as absolute aliases to these canonical store
  locations so all modules share the same mutable global state.  The trailing
  comment on each store names the primary Pascal unit and alias that
  declares it. }

interface

type
  TStr12 = string[12];

var
  G_1400: array[0..3] of Byte;  { HunterImage (UHUNT.PAS) }
  G_1404: array[0..3] of Byte;  { TerrainImage (UHUNT.PAS) }
  G_1408: array[0..3] of Byte;  { AnimalsImage (UHUNT.PAS) }
  G_140C: array[0..3] of Byte;  { SuppliesImage (UHUNT.PAS) }
  G_1410: array[0..0] of Byte;  { SoundFlag (UUI.PAS) }
  G_1411: array[0..0] of Byte;  { JoystickSaved (UUI.PAS) }
  G_1412: array[0..1] of Byte;  { EscCount (UUI.PAS) }
  Pad_1414: array[0..1] of Byte;  { padding }
  G_1416: array[0..1] of Byte;  { InputResult (UUI.PAS) }
  Pad_1418: array[0..1] of Byte;  { padding }
  G_141A: array[0..255] of Byte;  { Answer (UUI.PAS) }
  G_151A: array[0..1] of Byte;  { FortFlag (UARRIVAL.PAS) }
  G_151C: array[0..3] of Byte;  { SavedExitProc (UUI.PAS) }
  G_1520: array[0..0] of Byte;  { QuitRequested (OREGON.PAS) }
  Pad_1521: array[0..20] of Byte;  { padding }
  G_1536: array[0..3] of Byte;  { OldTimerVector (UUI.PAS) }
  G_153A: array[0..3] of Byte;  { TimerVector (UUI.PAS) }
  G_153E: array[0..3] of Byte;  { TimerCounter (UUI.PAS) }
  G_1542: array[0..1] of Byte;  { JoyXMin (UUI.PAS) }
  G_1544: array[0..1] of Byte;  { JoyXMax (UUI.PAS) }
  G_1546: array[0..1] of Byte;  { JoyYMin (UUI.PAS) }
  G_1548: array[0..1] of Byte;  { JoyYMax (UUI.PAS) }
  G_154A: array[0..0] of Byte;  { JoystickCalibrated (UUI.PAS) }
  G_154B: array[0..0] of Byte;  { LastButton1 (UUI.PAS) }
  G_154C: array[0..0] of Byte;  { LastButton2 (UUI.PAS) }
  Pad_154D: array[0..0] of Byte;  { padding }
  G_154E: array[0..1] of Byte;  { LastJoyX (UUI.PAS) }
  G_1550: array[0..1] of Byte;  { LastJoyY (UUI.PAS) }
  G_1552: array[0..0] of Byte;  { BetweenLandmarks (UTRAVEL.PAS) }
  Pad_1553: array[0..0] of Byte;  { padding }
  G_1554: array[0..1] of Byte;  { Choice (OREGON.PAS) }
  Pad_1556: array[0..1] of Byte;  { padding }
  G_1558: array[0..12] of Byte;  { SettingsName (UUI.PAS) }
  Pad_1565: array[0..0] of Byte;  { padding }
  G_1566: array[0..3] of Byte;  { SavedImage (UUI.PAS) }
  G_156A: array[0..1] of Byte;  { SavedImageSize (UUI.PAS) }
  G_156C: array[0..3] of Byte;  { BannerImage (UUI.PAS) }
  G_1570: array[0..1] of Byte;  { MenuChoice (UARRIVAL.PAS) }
  Pad_1572: array[0..1] of Byte;  { padding }
  G_1574: array[0..1] of Byte;  { PanelX (UUI.PAS) }
  G_1576: array[0..1] of Byte;  { PanelY (UUI.PAS) }
  G_1578: array[0..0] of Byte;  { PanelActive (UUI.PAS) }
  Pad_1579: array[0..0] of Byte;  { padding }
  G_157A: array[0..1] of Byte;  { CursorX (UUI.PAS) }
  G_157C: array[0..1] of Byte;  { CursorY (UUI.PAS) }
  G_157E: array[0..1] of Byte;  { SaveX (UUI.PAS) }
  G_1580: array[0..1] of Byte;  { SaveY (UUI.PAS) }
  G_1582: array[0..1] of Byte;  { TextTop (UUI.PAS) }
  G_1584: array[0..1] of Byte;  { TextBottom (UUI.PAS) }
  G_1586: array[0..0] of Byte;  { PartyAbort (UUI.PAS) }
  G_1587: array[0..0] of Byte;  { WinFlag (UTRAVEL.PAS) }
  G_1588: array[0..0] of Byte;  { Occupation (UARRIVAL.PAS) }
  G_1589: array[0..0] of Byte;  { PartyNames (UUI.PAS) }
  G_1589_hi: array[0..53] of Byte;  { continuation of G_1589: PartyNames (UUI.PAS) }
  G_15C0: array[0..0] of Byte;  { Day (UUI.PAS) }
  G_15C1: array[0..0] of Byte;  { Month (UUI.PAS) }
  G_15C2: array[0..1] of Byte;  { Year (UUI.PAS) }
  G_15C4: array[0..5] of Byte;  { OxenCount (UUI.PAS) }
  G_15CA: array[0..1] of Byte;  { FoodPounds (UUI.PAS) }
  G_15CC: array[0..0] of Byte;  { ClothingCount (UUI.PAS) }
  G_15CD: array[0..0] of Byte;  { Bullets (UUI.PAS) }
  G_15CD_hi: array[0..0] of Byte;  { continuation of G_15CD: Bullets (UUI.PAS) }
  G_15CF: array[0..0] of Byte;  { WagonWheels (UUI.PAS) }
  G_15D0: array[0..0] of Byte;  { WagonAxles (UUI.PAS) }
  G_15D1: array[0..0] of Byte;  { WagonTongues (UUI.PAS) }
  G_15D2: array[0..5] of Byte;  { Money (UUI.PAS) }
  G_15D8: array[0..5] of Byte;  { Health (UUI.PAS) }
  G_15DE: array[0..4] of Byte;  { PartyStatus (UUI.PAS) }
  G_15E3: array[0..0] of Byte;  { PartyDays (UUI.PAS) }
  G_15E3_hi: array[0..3] of Byte;  { continuation of G_15E3: PartyDays (UUI.PAS) }
  G_15E8: array[0..0] of Byte;  { Pace (UUI.PAS) }
  G_15E9: array[0..0] of Byte;  { Rations (UUI.PAS) }
  G_15EA: array[0..1] of Byte;  { CurrentLandmark (UUI.PAS) }
  G_15EC: array[0..5] of Byte;  { RiverVariation (UUI.PAS) }
  G_15F2: array[0..5] of Byte;  { RiverLevel (UUI.PAS) }
  G_15F8: array[0..17] of Byte;  { VisitedLandmarks (UTRAVEL.PAS) }
  G_160A: array[0..0] of Byte;  { VisitedCount (UTRAVEL.PAS) }
  G_160B: array[0..0] of Byte;  { TotalMiles (UTRAVEL.PAS) }
  G_160B_hi: array[0..0] of Byte;  { continuation of G_160B: TotalMiles (UTRAVEL.PAS) }
  G_160D: array[0..0] of Byte;  { MilesSinceLandmark (UTRAVEL.PAS) }
  G_160D_hi: array[0..0] of Byte;  { continuation of G_160D: MilesSinceLandmark (UTRAVEL.PAS) }
  G_160F: array[0..0] of Byte;  { DeathDateByte (UARRIVAL.PAS) }
  G_1610: array[0..0] of Byte;  { DeathPlaceByte (UARRIVAL.PAS) }
  G_1611: array[0..0] of Byte;  { HealthTrend (UUI.PAS) }
  G_1611_hi: array[0..4] of Byte;  { continuation of G_1611: HealthTrend (UUI.PAS) }
  G_1617: array[0..0] of Byte;  { FirstMenuFlag (UTRAVEL.PAS) }
  G_1618: array[0..0] of Byte;  { EnterFlag (UUI.PAS) }
  Pad_1619: array[0..0] of Byte;  { padding }
  G_161A: array[0..89] of Byte;  { EventThreshold (UTRAVEL.PAS) }
  G_1674: array[0..179] of Byte;  { HighScores (UUI.PAS) }
  G_1728: array[0..0] of Byte;  { TravelFlag1 (UARRIVAL.PAS) }
  G_1729: array[0..0] of Byte;  { AtLandmarkFlag (UTRAVEL.PAS) }
  G_172A: array[0..0] of Byte;  { SickCount (UUI.PAS) }
  G_172B: array[0..0] of Byte;  { HealthAdj (UUI.PAS) }
  G_172C: array[0..0] of Byte;  { ClimateZone (UUI.PAS) }
  Pad_172D: array[0..0] of Byte;  { padding }
  G_172E: array[0..1] of Byte;  { WeatherIndex (UUI.PAS) }
  G_1730: array[0..1] of Byte;  { WeatherValue (UUI.PAS) }
  G_1732: array[0..1] of Byte;  { WeatherChanged (UUI.PAS) }
  G_1734: array[0..5] of Byte;  { WeatherFactor1 (UUI.PAS) }
  G_173A: array[0..5] of Byte;  { WeatherFactor2 (UUI.PAS) }
  G_1740: array[0..1] of Byte;  { TalkCounter (UARRIVAL.PAS) }
  G_1742: array[0..54] of Byte;  { Tombstone (UTRAVEL.PAS) }
  Pad_1779: array[0..0] of Byte;  { padding }
  G_177A: array[0..1] of Byte;  { DrownedCount (UUI.PAS) }
  G_177C: array[0..0] of Byte;  { EventFlag (UARRIVAL.PAS) }
  Pad_177D: array[0..0] of Byte;  { padding }
  G_177E: array[0..10] of Byte;  { EventItem (UARRIVAL.PAS) }
  G_1789: array[0..0] of Byte;  { KeyResult (UARRIVAL.PAS) }
  G_178A: array[0..0] of Byte;  { KeyOne (UUI.PAS) }
  G_178B: array[0..0] of Byte;  { KeyTwo (UUI.PAS) }
  Pad_178C: array[0..5] of Byte;  { padding }
  G_1792: array[0..1] of Byte;  { TextCursorX (UUI.PAS) }
  G_1794: array[0..1] of Byte;  { TextCursorY (UUI.PAS) }
  G_1796: array[0..0] of Byte;  { SoundKey (UUI.PAS) }
  Pad_1797: array[0..0] of Byte;  { padding }
  G_1798: array[0..1] of Byte;  { FontHandle (UUI.PAS) }
  G_179A: array[0..0] of Byte;  { GraphicsColourFlag (UUI.PAS) }
  Pad_179B: array[0..0] of Byte;  { padding }
  G_179C: array[0..255] of Byte;  { ArchiveFileName (UIMAGE.PAS) }
  G_189C: array[0..1] of Byte;  { ImageHandle (UIMAGE.PAS) }

implementation

end.
