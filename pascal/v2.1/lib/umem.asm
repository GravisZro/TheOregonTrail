; UMEM.ASM -- v2.1 UMEM module 0x1DB80..0x1DE8F (0x310 bytes)
; Raw bytes from the original v2.1 image.

CODE    segment byte public
        assume  cs:CODE

        public  DISKFREE
        public  GETVERIFYFLAG
        public  SETVERIFYFLAG
        public  FINDFIRST
        public  FINDNEXT
        public  GETINTERRUPTVECTOR
        public  SETINTERRUPTVECTOR
        public  RESOLVEFILEPATH

        db 0B4h,030h,0CDh,021h,0CBh,05Eh,05Ah,059h,05Bh,0B0h,021h,050h
        db 053h,051h,052h,056h,055h,01Eh,08Bh,0ECh,09Ch,0BBh,04Ah,000h
        db 00Eh,053h,033h,0DBh,08Eh,0DBh,08Ah,05Eh,00Ch,0D1h,0E3h,0D1h
        db 0E3h,0C5h,01Fh,01Eh,053h,0C5h,076h,008h,0FCh,0ADh,050h,0ADh
        db 08Bh,0D8h,0ADh,08Bh,0C8h,0ADh,08Bh,0D0h,0ADh,08Bh,0E8h,0ADh
        db 050h,0ADh,08Bh,0F8h,0ADh,050h,0ADh,08Eh,0C0h,01Fh,05Eh,058h
        db 0FAh,0CBh,09Ch,006h,057h,055h,08Bh,0ECh,0C4h,07Eh,010h,0FCh
        db 0ABh,08Bh,0C3h,0ABh,08Bh,0C1h,0ABh,08Bh,0C2h,0ABh,058h,0ABh
        db 08Bh,0C6h,0ABh,058h,0ABh,08Ch,0D8h,0ABh,058h,0ABh,058h,0ABh
        db 01Fh,05Dh,0CAh,006h,000h,055h,08Bh,0ECh,0B4h,02Ah,0CDh,021h
        db 032h,0E4h,0C4h,07Eh,006h,0ABh,08Ah,0C2h,0C4h,07Eh,00Ah,0ABh
        db 08Ah,0C6h,0C4h,07Eh,00Eh,0ABh,091h,0C4h,07Eh,012h,0ABh,05Dh
        db 0CAh,010h,000h,055h,08Bh,0ECh,08Bh,04Eh,00Ah,08Ah,076h,008h
        db 08Ah,056h,006h,0B4h,02Bh,0CDh,021h,05Dh,0CAh,006h,000h,055h
        db 08Bh,0ECh,0B4h,02Ch,0CDh,021h,032h,0E4h,08Ah,0C2h,0C4h,07Eh
        db 006h,0ABh,08Ah,0C6h,0C4h,07Eh,00Ah,0ABh,08Ah,0C1h,0C4h,07Eh
        db 00Eh,0ABh,08Ah,0C5h,0C4h,07Eh,012h,0ABh,05Dh,0CAh,010h,000h
        db 055h,08Bh,0ECh,08Ah,06Eh,00Ch,08Ah,04Eh,00Ah,08Ah,076h,008h
        db 08Ah,056h,006h,0B4h,02Dh,0CDh,021h,05Dh,0CAh,008h,000h
GETVERIFYFLAG:
        db 055h,08Bh,0ECh,0B8h,000h,033h,0CDh,021h,0C4h,07Eh,006h,026h
        db 088h,015h,05Dh,0CAh,004h,000h
SETVERIFYFLAG:
        db 055h,08Bh,0ECh,08Ah,056h,006h,0B8h,001h,033h,0CDh,021h,05Dh
        db 0CAh,002h,000h
DISKFREE:
        db 055h,08Bh,0ECh,08Ah,056h,006h,0B4h,036h,0CDh,021h,08Bh,0D0h
        db 03Dh,0FFh,0FFh,074h,004h,0F7h,0E1h,0F7h,0E3h,05Dh,0CAh,002h
        db 000h,055h,08Bh,0ECh,08Ah,056h,006h,0B4h,036h,0CDh,021h,08Bh
        db 0DAh,08Bh,0D0h,03Dh,0FFh,0FFh,074h,004h,0F7h,0E1h,0F7h,0E3h
        db 05Dh,0CAh,002h,000h,055h,08Bh,0ECh,0C4h,07Eh,00Ah,026h,08Bh
        db 01Dh,0B8h,000h,057h,0CDh,021h,073h,006h,033h,0C9h,033h,0D2h
        db 0EBh,002h,033h,0C0h,0A3h,0DEh,03Bh,0C4h,07Eh,006h,0FCh,091h
        db 0ABh,092h,0ABh,05Dh,0CAh,008h,000h,055h,08Bh,0ECh,0C4h,07Eh
        db 00Ah,026h,08Bh,01Dh,08Bh,04Eh,006h,08Bh,056h,008h,0B8h,001h
        db 057h,0CDh,021h,072h,002h,033h,0C0h,0A3h,0DEh,03Bh,05Dh,0CAh
        db 008h,000h
FINDFIRST:
        db 055h,08Bh,0ECh,083h,0ECh,050h,01Eh,0C5h,076h,00Ch,08Dh,07Eh
        db 0B0h,016h,007h,0FCh,0ACh,03Ch,04Fh,072h,002h,0B0h,04Fh,098h
        db 091h,0F3h,0A4h,032h,0C0h,0AAh,0C5h,056h,006h,0B4h,01Ah,0CDh
        db 021h,08Dh,056h,0B0h,016h,01Fh,08Bh,04Eh,00Ah,0B4h,04Eh,0CDh
        db 021h,01Fh,0C4h,07Eh,006h,0E8h,020h,000h,08Bh,0E5h,05Dh,0CAh
        db 00Ah,000h
FINDNEXT:
        db 055h,08Bh,0ECh,01Eh,0C5h,056h,006h,0B4h,01Ah,0CDh,021h,01Fh
        db 0B4h,04Fh,0CDh,021h,0C4h,07Eh,006h,0E8h,004h,000h,05Dh,0CAh
        db 004h,000h,072h,01Dh,083h,0C7h,01Eh,01Eh,006h,01Fh,032h,0C0h
        db 0B9h,000h,001h,0FCh,0F2h,0AEh,0F6h,0D1h,08Ah,0C1h,04Fh,08Bh
        db 0F7h,04Eh,0FDh,0F3h,0A4h,0AAh,01Fh,033h,0C0h,0A3h,0DEh,03Bh
        db 0C3h,055h,08Bh,0ECh,0C4h,07Eh,006h,0FCh,08Bh,046h,00Ch,0B1h
        db 009h,0D3h,0E8h,005h,0BCh,007h,0ABh,08Bh,046h,00Ch,0B1h,005h
        db 0D3h,0E8h,025h,00Fh,000h,0ABh,08Bh,046h,00Ch,025h,01Fh,000h
        db 0ABh,08Bh,046h,00Ah,0B1h,00Bh,0D3h,0E8h,0ABh,08Bh,046h,00Ah
        db 0B1h,005h,0D3h,0E8h,025h,03Fh,000h,0ABh,08Bh,046h,00Ah,025h
        db 01Fh,000h,0D1h,0E0h,0ABh,05Dh,0CAh,008h,000h,055h,08Bh,0ECh
        db 01Eh,0C5h,076h,00Ah,0FCh,0ADh,02Dh,0BCh,007h,0B1h,009h,0D3h
        db 0E0h,092h,0ADh,0B1h,005h,0D3h,0E0h,003h,0D0h,0ADh,003h,0D0h
        db 0ADh,0B1h,00Bh,0D3h,0E0h,093h,0ADh,0B1h,005h,0D3h,0E0h,003h
        db 0D8h,0ADh,0D1h,0E8h,003h,0C3h,01Fh,0C4h,07Eh,006h,0ABh,092h
        db 0ABh,05Dh,0CAh,008h,000h
GETINTERRUPTVECTOR:
        db 055h,08Bh,0ECh,08Ah,046h,00Ah,0B4h,035h,0CDh,021h,08Ch,0C0h
        db 0C4h,07Eh,006h,0FCh,093h,0ABh,093h,0ABh,05Dh,0CAh,006h,000h
SETINTERRUPTVECTOR:
        db 055h,08Bh,0ECh,01Eh,0C5h,056h,006h,08Ah,046h,00Ah,0B4h,025h
        db 0CDh,021h,01Fh,05Dh,0CAh,006h,000h
RESOLVEFILEPATH:
        db 055h,08Bh,0ECh,01Eh,0FCh,0C5h,076h,006h,0ACh,08Ah,0D8h,032h
        db 0FFh,003h,0DEh,0C4h,07Eh,00Eh,047h,056h,01Eh,0C5h,076h,00Ah
        db 0ACh,08Ah,0C8h,032h,0EDh,0F3h,0A4h,032h,0C0h,0AAh,04Fh,0B8h
        db 000h,043h,0C5h,056h,00Eh,042h,0CDh,021h,01Fh,05Eh,072h,006h
        db 0F7h,0C1h,018h,000h,074h,025h,0C4h,07Eh,00Eh,047h,03Bh,0F3h
        db 074h,01Dh,032h,0C0h,08Ah,0E0h,0ACh,03Ch,03Bh,074h,005h,0AAh
        db 03Bh,0F3h,075h,0F4h,080h,0FCh,03Ah,074h,0C2h,080h,0FCh,05Ch
        db 074h,0BDh,0B0h,05Ch,0AAh,0EBh,0B8h,08Bh,0C7h,0C4h,07Eh,00Eh
        db 02Bh,0C7h,048h,0AAh,01Fh,05Dh,0CAh,008h,000h,000h,000h,000h
        db 000h,000h,000h,000h

CODE    ends
        end
