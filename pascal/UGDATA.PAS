unit UGData;

{ Reconstructed game data tables from the shared data segment. }
{ Source offsets are DS-relative addresses in the original executable. }

interface

type
  TAnimalVelocity = record
    DX, DY: Integer;
  end;

  TLandmark = record
    Name: string[27];
    Field0: Byte;      { DS:0x8b2: 20 before Fort Laramie, 12 afterwards }
    NextLandmark: Byte;
    AltNext: Byte;
    Distance: Byte;
    AltDistance: Byte;
    MapX: Word;
    MapY: Word;
  end;

const
  LandmarkCount = 18;
  Landmarks: array[0..17] of TLandmark = (
    (
      Name: 'Independence';
      Field0: 20;
      NextLandmark: 1;
      AltNext: 0;
      Distance: 102;
      AltDistance: 0;
      MapX: 579;
      MapY: 149
    ),
    (
      Name: 'the Kansas River crossing';
      Field0: 20;
      NextLandmark: 2;
      AltNext: 0;
      Distance: 83;
      AltDistance: 0;
      MapX: 551;
      MapY: 145
    ),
    (
      Name: 'the Big Blue River crossing';
      Field0: 20;
      NextLandmark: 3;
      AltNext: 0;
      Distance: 119;
      AltDistance: 0;
      MapX: 535;
      MapY: 136
    ),
    (
      Name: 'Fort Kearney';
      Field0: 20;
      NextLandmark: 4;
      AltNext: 0;
      Distance: 250;
      AltDistance: 0;
      MapX: 503;
      MapY: 134
    ),
    (
      Name: 'Chimney Rock';
      Field0: 20;
      NextLandmark: 5;
      AltNext: 0;
      Distance: 86;
      AltDistance: 0;
      MapX: 461;
      MapY: 130
    ),
    (
      Name: 'Fort Laramie';
      Field0: 12;
      NextLandmark: 6;
      AltNext: 0;
      Distance: 190;
      AltDistance: 0;
      MapX: 414;
      MapY: 123
    ),
    (
      Name: 'Independence Rock';
      Field0: 12;
      NextLandmark: 7;
      AltNext: 0;
      Distance: 102;
      AltDistance: 0;
      MapX: 371;
      MapY: 111
    ),
    (
      Name: 'South Pass';
      Field0: 12;
      NextLandmark: 9;
      AltNext: 8;
      Distance: 57;
      AltDistance: 125;
      MapX: 338;
      MapY: 117
    ),
    (
      Name: 'Fort Bridger';
      Field0: 12;
      NextLandmark: 10;
      AltNext: 0;
      Distance: 162;
      AltDistance: 0;
      MapX: 305;
      MapY: 136
    ),
    (
      Name: 'Green River crossing';
      Field0: 12;
      NextLandmark: 10;
      AltNext: 0;
      Distance: 144;
      AltDistance: 0;
      MapX: 306;
      MapY: 121
    ),
    (
      Name: 'Soda Springs';
      Field0: 12;
      NextLandmark: 11;
      AltNext: 0;
      Distance: 57;
      AltDistance: 0;
      MapX: 292;
      MapY: 116
    ),
    (
      Name: 'Fort Hall';
      Field0: 12;
      NextLandmark: 12;
      AltNext: 0;
      Distance: 182;
      AltDistance: 0;
      MapX: 257;
      MapY: 107
    ),
    (
      Name: 'the Snake River crossing';
      Field0: 12;
      NextLandmark: 13;
      AltNext: 0;
      Distance: 114;
      AltDistance: 0;
      MapX: 212;
      MapY: 100
    ),
    (
      Name: 'Fort Boise';
      Field0: 12;
      NextLandmark: 14;
      AltNext: 0;
      Distance: 160;
      AltDistance: 0;
      MapX: 194;
      MapY: 85
    ),
    (
      Name: 'the Blue Mountains';
      Field0: 12;
      NextLandmark: 15;
      AltNext: 16;
      Distance: 55;
      AltDistance: 125;
      MapX: 165;
      MapY: 71
    ),
    (
      Name: 'Fort Walla Walla';
      Field0: 12;
      NextLandmark: 16;
      AltNext: 0;
      Distance: 120;
      AltDistance: 0;
      MapX: 160;
      MapY: 57
    ),
    (
      Name: 'The Dalles';
      Field0: 12;
      NextLandmark: 17;
      AltNext: 0;
      Distance: 100;
      AltDistance: 0;
      MapX: 139;
      MapY: 62
    ),
    (
      Name: 'the Willamette Valley';
      Field0: 12;
      NextLandmark: 99;
      AltNext: 0;
      Distance: 0;
      AltDistance: 0;
      MapX: 109;
      MapY: 62
    )
  );

  { DS:0x6cc }
  MonthNames: array[0..11] of string[10] = (
    'January',
    'February',
    'March',
    'April',
    'May',
    'June',
    'July',
    'August',
    'September',
    'October',
    'November',
    'December'
  );

  { DS:0xc88 }
  WeatherNames: array[0..9] of string[10] = (
    'very cold',
    'cold',
    'cool',
    'warm',
    'hot',
    'very hot',
    'rainy',
    'snowy',
    'very rainy',
    'very snowy'
  );

  { DS:0xcf6 }
  HealthNames: array[0..3] of string[10] = (
    'good',
    'fair',
    'poor',
    'very poor'
  );

  { DS:0xd22 }
  PaceNames: array[0..2] of string[10] = (
    'steady',
    'strenuous',
    'grueling'
  );

  { DS:0xd44 }
  RationNames: array[0..2] of string[10] = (
    'filling',
    'meager',
    'bare bones'
  );

  { DS:0xd5f..: illness names }
  IllnessNames: array[0..5] of string[10] = (
    'exhaustion',
    'typhoid',
    'cholera',
    'measles',
    'dysentery',
    'a fever'
  );

  { DS:0x354: hunting animal velocity/direction pairs }
  AnimalVelocities: array[0..3] of TAnimalVelocity = (
    (DX: 0; DY: 4), (DX: 4; DY: 2), (DX: 4; DY: 0), (DX: 4; DY: -2)
  );

implementation

end.
