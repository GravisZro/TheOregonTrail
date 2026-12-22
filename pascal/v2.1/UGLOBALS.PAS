unit UGlobals;

{ Canonical shared game data-segment variables for the v2.1 layout.
  Hand-migrated from the original DS image (data segment at 0x23480).
  The initialized game data now lives in UPCX.CDATA slices; this unit holds
  the mutable BSS globals only.  The trailing comment on each store names the
  primary Pascal unit and alias that declares it. }

interface

type
  TStr12 = string[12];

var
  G_1572: array[0..3] of Byte;  { HunterImage (UHUNT.PAS) }
  G_1576: array[0..3] of Byte;  { TerrainImage (UHUNT.PAS) }
  G_157A: array[0..3] of Byte;  { AnimalsImage (UHUNT.PAS) }
  G_157E: array[0..3] of Byte;  { SuppliesImage (UHUNT.PAS) }
  G_1582: array[0..0] of Byte;  { SoundFlag (UUI.PAS) }
  G_1583: array[0..0] of Byte;  { JoystickSaved (UUI.PAS) }
  G_1584: array[0..1] of Byte;  { EscCount (UUI.PAS) }
  Pad1588: array[0..1] of Byte;  { padding }
  G_1588: array[0..1] of Byte;  { InputResult (UUI.PAS) }
  Pad158C: array[0..1] of Byte;  { padding }
  G_158C: array[0..255] of Byte;  { Answer (UUI.PAS) }
  G_168C: array[0..1] of Byte;  { FortFlag (UARRIVAL.PAS) }
  G_168E: array[0..3] of Byte;  { SavedExitProc (UUI.PAS) }
  G_1692: array[0..0] of Byte;  { VerifyFlag (UUI.PAS) }
  G_1693: array[0..0] of Byte;  { GameQuitFlag (UUI.PAS) }
  Pad16AA: array[0..21] of Byte;  { padding }
  G_16AA: array[0..3] of Byte;  { OldTimerVector (UUI.PAS) }
  G_16AE: array[0..3] of Byte;  { TimerVector (UUI.PAS) }
  G_16B2: array[0..3] of Byte;  { TimerCounter (UUI.PAS) }
  G_16B6: array[0..1] of Byte;  { JoyXMin (UUI.PAS) }
  G_16B8: array[0..1] of Byte;  { JoyXMax (UUI.PAS) }
  G_16BA: array[0..1] of Byte;  { JoyYMin (UUI.PAS) }
  G_16BC: array[0..1] of Byte;  { JoyYMax (UUI.PAS) }
  G_16BE: array[0..0] of Byte;  { JoystickCalibrated (UUI.PAS) }
  G_16BF: array[0..0] of Byte;  { LastButton1 (UUI.PAS) }
  G_16C0: array[0..0] of Byte;  { LastButton2 (UUI.PAS) }
  Pad16C2: array[0..0] of Byte;  { padding }
  G_16C2: array[0..1] of Byte;  { LastJoyX (UUI.PAS) }
  G_16C4: array[0..1] of Byte;  { LastJoyY (UUI.PAS) }
  G_16C6: array[0..0] of Byte;  { BetweenLandmarks (UTRAVEL.PAS) }
  Pad16C8: array[0..0] of Byte;  { padding }
  G_16C8: array[0..1] of Byte;  { SavedY (USETUP.PAS) }
  Pad16CC: array[0..1] of Byte;  { padding }
  G_16CC: array[0..12] of Byte;  { SettingsName (UUI.PAS) }
  Pad16D9: array[0..0] of Byte;  { padding }
  G_16DA: array[0..255] of Byte;  { SaveName (USETUP.PAS) }
  G_17DA: array[0..3] of Byte;  { SavedImage (UUI.PAS) }
  G_17DE: array[0..1] of Byte;  { SavedImageSize (UUI.PAS) }
  G_17E0: array[0..3] of Byte;  { BannerImage (UUI.PAS) }
  G_17E4: array[0..1] of Byte;  { MenuChoice (UARRIVAL.PAS) }
  Pad17E8: array[0..1] of Byte;  { padding }
  G_17E8: array[0..1] of Byte;  { PanelX (UUI.PAS) }
  G_17EA: array[0..1] of Byte;  { PanelY (UUI.PAS) }
  G_17EC: array[0..0] of Byte;  { PanelActive (UUI.PAS) }
  Pad17EE: array[0..0] of Byte;  { padding }
  G_17EE: array[0..1] of Byte;  { CursorX (UUI.PAS) }
  G_17F0: array[0..1] of Byte;  { CursorY (UUI.PAS) }
  G_17F2: array[0..1] of Byte;  { SaveX (UUI.PAS) }
  G_17F4: array[0..1] of Byte;  { SaveY (UUI.PAS) }
  G_17F6: array[0..1] of Byte;  { TextTop (UUI.PAS) }
  G_17F8: array[0..1] of Byte;  { TextBottom (UUI.PAS) }
  G_17FA: array[0..0] of Byte;  { PartyAbort (UUI.PAS) }
  G_17FB: array[0..0] of Byte;  { WinFlag (UTRAVEL.PAS) }
  Pad17FD: array[0..0] of Byte;  { padding }
  G_17FD: array[0..0] of Byte;  { Occupation (UARRIVAL.PAS) }
  G_17FE: array[0..54] of Byte;  { PartyNames (UUI.PAS) }
  G_1835: array[0..0] of Byte;  { Day (UUI.PAS) }
  G_1836: array[0..0] of Byte;  { Month (UUI.PAS) }
  G_1837: array[0..0] of Byte;  { Year (UUI.PAS) }
  G_1837_hi: array[0..0] of Byte;  { continuation of G_1837: Year (UUI.PAS) }
  G_1839: array[0..0] of Byte;  { OxenCount (UUI.PAS) }
  G_1839_hi: array[0..4] of Byte;  { continuation of G_1839: OxenCount (UUI.PAS) }
  G_183F: array[0..0] of Byte;  { FoodPounds (UUI.PAS) }
  G_183F_hi: array[0..0] of Byte;  { continuation of G_183F: FoodPounds (UUI.PAS) }
  G_1841: array[0..0] of Byte;  { ClothingCount (UUI.PAS) }
  G_1842: array[0..1] of Byte;  { Bullets (UUI.PAS) }
  G_1844: array[0..0] of Byte;  { WagonWheels (UUI.PAS) }
  G_1845: array[0..0] of Byte;  { WagonAxles (UUI.PAS) }
  G_1846: array[0..0] of Byte;  { WagonTongues (UUI.PAS) }
  G_1847: array[0..0] of Byte;  { Money (UUI.PAS) }
  G_1847_hi: array[0..4] of Byte;  { continuation of G_1847: Money (UUI.PAS) }
  G_184D: array[0..0] of Byte;  { Health (UUI.PAS) }
  G_184D_hi: array[0..4] of Byte;  { continuation of G_184D: Health (UUI.PAS) }
  G_1853: array[0..0] of Byte;  { PartyStatus (UUI.PAS) }
  G_1853_hi: array[0..3] of Byte;  { continuation of G_1853: PartyStatus (UUI.PAS) }
  G_1858: array[0..4] of Byte;  { PartyDays (UUI.PAS) }
  G_185D: array[0..0] of Byte;  { Pace (UUI.PAS) }
  G_185E: array[0..0] of Byte;  { Rations (UUI.PAS) }
  G_185F: array[0..0] of Byte;  { CurrentLandmark (UUI.PAS) }
  G_185F_hi: array[0..0] of Byte;  { continuation of G_185F: CurrentLandmark (UUI.PAS) }
  G_1861: array[0..0] of Byte;  { RiverVariation (UUI.PAS) }
  G_1861_hi: array[0..4] of Byte;  { continuation of G_1861: RiverVariation (UUI.PAS) }
  G_1867: array[0..0] of Byte;  { RiverLevel (UUI.PAS) }
  G_1867_hi: array[0..4] of Byte;  { continuation of G_1867: RiverLevel (UUI.PAS) }
  G_186D: array[0..0] of Byte;  { VisitedLandmarks (UTRAVEL.PAS) }
  G_186D_hi: array[0..16] of Byte;  { continuation of G_186D: VisitedLandmarks (UTRAVEL.PAS) }
  G_187F: array[0..0] of Byte;  { VisitedCount (UTRAVEL.PAS) }
  G_1880: array[0..1] of Byte;  { TotalMiles (UTRAVEL.PAS) }
  G_1882: array[0..1] of Byte;  { MilesSinceLandmark (UTRAVEL.PAS) }
  G_1884: array[0..0] of Byte;  { DeathDateByte (UARRIVAL.PAS) }
  G_1885: array[0..0] of Byte;  { DeathPlaceByte (UARRIVAL.PAS) }
  G_1886: array[0..5] of Byte;  { HealthTrend (UUI.PAS) }
  G_188C: array[0..0] of Byte;  { FirstMenuFlag (UTRAVEL.PAS) }
  G_188D: array[0..0] of Byte;  { EnterFlag (UUI.PAS) }
  G_188E: array[0..89] of Byte;  { EventThreshold (UTRAVEL.PAS) }
  G_18E8: array[0..179] of Byte;  { HighScores (UUI.PAS) }
  G_199C: array[0..0] of Byte;  { TravelFlag1 (UARRIVAL.PAS) }
  G_199D: array[0..0] of Byte;  { AtLandmarkFlag (UTRAVEL.PAS) }
  G_199E: array[0..0] of Byte;  { SickCount (UUI.PAS) }
  G_199F: array[0..0] of Byte;  { HealthAdj (UUI.PAS) }
  G_19A0: array[0..0] of Byte;  { ClimateZone (UUI.PAS) }
  Pad19A2: array[0..0] of Byte;  { padding }
  G_19A2: array[0..1] of Byte;  { WeatherIndex (UUI.PAS) }
  G_19A4: array[0..1] of Byte;  { WeatherValue (UUI.PAS) }
  G_19A6: array[0..1] of Byte;  { WeatherChanged (UUI.PAS) }
  G_19A8: array[0..5] of Byte;  { WeatherFactor1 (UUI.PAS) }
  G_19AE: array[0..5] of Byte;  { WeatherFactor2 (UUI.PAS) }
  G_19B4: array[0..1] of Byte;  { TalkCounter (UARRIVAL.PAS) }
  G_19B6: array[0..54] of Byte;  { Tombstone (UTRAVEL.PAS) }
  Pad19EE: array[0..0] of Byte;  { padding }
  G_19EE: array[0..1] of Byte;  { DrownedCount (UUI.PAS) }
  G_19F0: array[0..0] of Byte;  { EventFlag (UARRIVAL.PAS) }
  Pad19F2: array[0..0] of Byte;  { padding }
  G_19F2: array[0..10] of Byte;  { EventItem (UARRIVAL.PAS) }
  G_19FD: array[0..0] of Byte;  { KeyResult (UARRIVAL.PAS) }
  G_19FE: array[0..0] of Byte;  { KeyOne (UUI.PAS) }
  G_19FF: array[0..0] of Byte;  { KeyTwo (UUI.PAS) }
  Pad1A06: array[0..5] of Byte;  { padding }
  G_1A06: array[0..1] of Byte;  { TextCursorX (UUI.PAS) }
  G_1A08: array[0..1] of Byte;  { TextCursorY (UUI.PAS) }
  G_1A0A: array[0..0] of Byte;  { SoundKey (UUI.PAS) }
  Pad1A0C: array[0..0] of Byte;  { padding }
  G_1A0C: array[0..1] of Byte;  { FontHandle (UUI.PAS) }
  G_1A0E: array[0..0] of Byte;  { DiskRetry (UUI.PAS) }
  Pad1A10: array[0..0] of Byte;  { padding }
  G_1A10: array[0..1] of Byte;  { GraphicsColourFlag (UUI.PAS) }
  G_1A12: array[0..253] of Byte;  { ArchiveFileName (UIMAGE.PAS) }
  G_1B10: array[0..1] of Byte;  { v2.1-only; no unit alias }
  G_1B12: array[0..1] of Byte;  { ImageHandle (UIMAGE.PAS) }

implementation

end.
