; BGI / Turbo Pascal Graph unit statically linked module (image base 0x1ceb0)
; Extracted from re/oregon_annotated.asm, image offsets 0x1ceb0:0055..0x2041f.
; This is Borland Graphics Interface code from Turbo Pascal 5.0 GRAPH.TPU.
; Runtime driver files: original/v2.0/CGA.BGI and original/v2.0/VGA256.BGI.

0x1ceb0:0055 55             push bp ; FUNC
0x1ceb0:0056 89e5           mov bp, sp
0x1ceb0:0058 803ee83800     cmp byte ptr [0x38e8], 0
0x1ceb0:005d 751e           jne 0x7d
0x1ceb0:005f bf543a         mov di, 0x3a54
0x1ceb0:0062 1e             push ds
0x1ceb0:0063 57             push di
0x1ceb0:0064 bf0000         mov di, 0
0x1ceb0:0067 0e             push cs
0x1ceb0:0068 57             push di
0x1ceb0:0069 31c0           xor ax, ax
0x1ceb0:006b 50             push ax
0x1ceb0:006c 9adb14b430     lcall 0x30b4, 0x14db
0x1ceb0:0071 9a5e14b430     lcall 0x30b4, 0x145e
0x1ceb0:0076 9a0e02b430     lcall 0x30b4, 0x20e
0x1ceb0:007b eb1c           jmp 0x99
0x1ceb0:007d bf543a         mov di, 0x3a54
0x1ceb0:0080 1e             push ds
0x1ceb0:0081 57             push di
0x1ceb0:0082 bf3400         mov di, 0x34
0x1ceb0:0085 0e             push cs
0x1ceb0:0086 57             push di
0x1ceb0:0087 31c0           xor ax, ax
0x1ceb0:0089 50             push ax
0x1ceb0:008a 9adb14b430     lcall 0x30b4, 0x14db
0x1ceb0:008f 9a5e14b430     lcall 0x30b4, 0x145e
0x1ceb0:0094 9a0e02b430     lcall 0x30b4, 0x20e
0x1ceb0:0099 b80100         mov ax, 1
0x1ceb0:009c 9ad800b430     lcall 0x30b4, 0xd8
0x1ceb0:00a1 89ec           mov sp, bp
0x1ceb0:00a3 5d             pop bp
0x1ceb0:00a4 cb             retf 
0x1ceb0:00a5 55             push bp ; FUNC
0x1ceb0:00a6 89e5           mov bp, sp
0x1ceb0:00a8 83ec02         sub sp, 2
0x1ceb0:00ab a1b238         mov ax, word ptr [0x38b2]
0x1ceb0:00ae 8946fe         mov word ptr [bp - 2], ax
0x1ceb0:00b1 31c0           xor ax, ax
0x1ceb0:00b3 a3b238         mov word ptr [0x38b2], ax
0x1ceb0:00b6 8b46fe         mov ax, word ptr [bp - 2]
0x1ceb0:00b9 89ec           mov sp, bp
0x1ceb0:00bb 5d             pop bp
0x1ceb0:00bc cb             retf 
0x1ceb0:0115 55             push bp ; FUNC
0x1ceb0:0116 89e5           mov bp, sp
0x1ceb0:0118 83ec08         sub sp, 8
0x1ceb0:011b c47e08         les di, ptr [bp + 8]
0x1ceb0:011e 268b05         mov ax, word ptr es:[di]
0x1ceb0:0121 01460c         add word ptr [bp + 0xc], ax
0x1ceb0:0124 8b460c         mov ax, word ptr [bp + 0xc]
0x1ceb0:0127 b90400         mov cx, 4
0x1ceb0:012a d3e8           shr ax, cl
0x1ceb0:012c 03460e         add ax, word ptr [bp + 0xe]
0x1ceb0:012f 8bd0           mov dx, ax
0x1ceb0:0131 31c0           xor ax, ax
0x1ceb0:0133 8946f8         mov word ptr [bp - 8], ax
0x1ceb0:0136 8956fa         mov word ptr [bp - 6], dx
0x1ceb0:0139 8b460c         mov ax, word ptr [bp + 0xc]
0x1ceb0:013c 250f00         and ax, 0xf
0x1ceb0:013f 09c0           or ax, ax
0x1ceb0:0141 7421           je 0x164
0x1ceb0:0143 c47e0c         les di, ptr [bp + 0xc]
0x1ceb0:0146 06             push es
0x1ceb0:0147 57             push di
0x1ceb0:0148 c47ef8         les di, ptr [bp - 8]
0x1ceb0:014b 06             push es
0x1ceb0:014c 57             push di
0x1ceb0:014d c47e04         les di, ptr [bp + 4]
0x1ceb0:0150 26ff35         push word ptr es:[di]
0x1ceb0:0153 9af717b430     lcall 0x30b4, 0x17f7
0x1ceb0:0158 8b460c         mov ax, word ptr [bp + 0xc]
0x1ceb0:015b 250f00         and ax, 0xf
0x1ceb0:015e c47e08         les di, ptr [bp + 8]
0x1ceb0:0161 262905         sub word ptr es:[di], ax
0x1ceb0:0164 c446f8         les ax, ptr [bp - 8]
0x1ceb0:0167 8cc2           mov dx, es
0x1ceb0:0169 8946fc         mov word ptr [bp - 4], ax
0x1ceb0:016c 8956fe         mov word ptr [bp - 2], dx
0x1ceb0:016f 8b46fc         mov ax, word ptr [bp - 4]
0x1ceb0:0172 8b56fe         mov dx, word ptr [bp - 2]
0x1ceb0:0175 89ec           mov sp, bp
0x1ceb0:0177 5d             pop bp
0x1ceb0:0178 c20c00         ret 0xc
0x1ceb0:017e 55             push bp ; FUNC
0x1ceb0:017f 89e5           mov bp, sp
0x1ceb0:0181 81ec0801       sub sp, 0x108
0x1ceb0:0185 803ee83800     cmp byte ptr [0x38e8], 0
0x1ceb0:018a 740e           je 0x19a
0x1ceb0:018c c706b238f5ff   mov word ptr [0x38b2], 0xfff5
0x1ceb0:0192 c746fef5ff     mov word ptr [bp - 2], 0xfff5
0x1ceb0:0197 e9d300         jmp 0x26d
0x1ceb0:019a c706b238fcff   mov word ptr [0x38b2], 0xfffc
0x1ceb0:01a0 c746fefcff     mov word ptr [bp - 2], 0xfffc
0x1ceb0:01a5 8dbef8fe       lea di, [bp - 0x108]
0x1ceb0:01a9 16             push ss
0x1ceb0:01aa 57             push di
0x1ceb0:01ab c47e06         les di, ptr [bp + 6]
0x1ceb0:01ae 06             push es
0x1ceb0:01af 57             push di
0x1ceb0:01b0 b80200         mov ax, 2
0x1ceb0:01b3 50             push ax
0x1ceb0:01b4 9a6107b430     lcall 0x30b4, 0x761
0x1ceb0:01b9 bf7b01         mov di, 0x17b
0x1ceb0:01bc 0e             push cs
0x1ceb0:01bd 57             push di
0x1ceb0:01be 9a2407b430     lcall 0x30b4, 0x724
0x1ceb0:01c3 7403           je 0x1c8
0x1ceb0:01c5 e9a500         jmp 0x26d
0x1ceb0:01c8 8b4606         mov ax, word ptr [bp + 6]
0x1ceb0:01cb 058000         add ax, 0x80
0x1ceb0:01ce 8b5608         mov dx, word ptr [bp + 8]
0x1ceb0:01d1 8946fa         mov word ptr [bp - 6], ax
0x1ceb0:01d4 8956fc         mov word ptr [bp - 4], dx
0x1ceb0:01d7 c47efa         les di, ptr [bp - 6]
0x1ceb0:01da 897ef4         mov word ptr [bp - 0xc], di
0x1ceb0:01dd 8c46f6         mov word ptr [bp - 0xa], es
0x1ceb0:01e0 c47ef4         les di, ptr [bp - 0xc]
0x1ceb0:01e3 26807d0602     cmp byte ptr es:[di + 6], 2
0x1ceb0:01e8 720a           jb 0x1f4
0x1ceb0:01ea c47ef4         les di, ptr [bp - 0xc]
0x1ceb0:01ed 26807d0801     cmp byte ptr es:[di + 8], 1
0x1ceb0:01f2 7602           jbe 0x1f6
0x1ceb0:01f4 eb77           jmp 0x26d
0x1ceb0:01f6 a15238         mov ax, word ptr [0x3852]
0x1ceb0:01f9 8946f2         mov word ptr [bp - 0xe], ax
0x1ceb0:01fc 31c0           xor ax, ax
0x1ceb0:01fe 3b46f2         cmp ax, word ptr [bp - 0xe]
0x1ceb0:0201 7f6a           jg 0x26d
0x1ceb0:0203 8946f8         mov word ptr [bp - 8], ax
0x1ceb0:0206 eb03           jmp 0x20b
0x1ceb0:0208 ff46f8         inc word ptr [bp - 8]
0x1ceb0:020b 8b46f8         mov ax, word ptr [bp - 8]
0x1ceb0:020e ba1a00         mov dx, 0x1a
0x1ceb0:0211 f7e2           mul dx
0x1ceb0:0213 8bf8           mov di, ax
0x1ceb0:0215 81c77a11       add di, 0x117a
0x1ceb0:0219 1e             push ds
0x1ceb0:021a 57             push di
0x1ceb0:021b c47ef4         les di, ptr [bp - 0xc]
0x1ceb0:021e 81c70a00       add di, 0xa
0x1ceb0:0222 06             push es
0x1ceb0:0223 57             push di
0x1ceb0:0224 9a2407b430     lcall 0x30b4, 0x724
0x1ceb0:0229 753a           jne 0x265
0x1ceb0:022b ff7608         push word ptr [bp + 8]
0x1ceb0:022e ff7606         push word ptr [bp + 6]
0x1ceb0:0231 c47ef4         les di, ptr [bp - 0xc]
0x1ceb0:0234 06             push es
0x1ceb0:0235 57             push di
0x1ceb0:0236 c47ef4         les di, ptr [bp - 0xc]
0x1ceb0:0239 81c70400       add di, 4
0x1ceb0:023d 06             push es
0x1ceb0:023e 57             push di
0x1ceb0:023f e8d3fe         call 0x115
0x1ceb0:0242 8bc8           mov cx, ax
0x1ceb0:0244 8bda           mov bx, dx
0x1ceb0:0246 8b46f8         mov ax, word ptr [bp - 8]
0x1ceb0:0249 ba1a00         mov dx, 0x1a
0x1ceb0:024c f7e2           mul dx
0x1ceb0:024e 8bf8           mov di, ax
0x1ceb0:0250 898d9011       mov word ptr [di + 0x1190], cx
0x1ceb0:0254 899d9211       mov word ptr [di + 0x1192], bx
0x1ceb0:0258 8b46f8         mov ax, word ptr [bp - 8]
0x1ceb0:025b 8946fe         mov word ptr [bp - 2], ax
0x1ceb0:025e 31c0           xor ax, ax
0x1ceb0:0260 a3b238         mov word ptr [0x38b2], ax
0x1ceb0:0263 eb08           jmp 0x26d
0x1ceb0:0265 8b46f8         mov ax, word ptr [bp - 8]
0x1ceb0:0268 3b46f2         cmp ax, word ptr [bp - 0xe]
0x1ceb0:026b 759b           jne 0x208
0x1ceb0:026d 8b46fe         mov ax, word ptr [bp - 2]
0x1ceb0:0270 89ec           mov sp, bp
0x1ceb0:0272 5d             pop bp
0x1ceb0:0273 ca0400         retf 4
0x1ceb0:0279 55             push bp ; FUNC
0x1ceb0:027a 89e5           mov bp, sp
0x1ceb0:027c 81ec1201       sub sp, 0x112
0x1ceb0:0280 c706b238f3ff   mov word ptr [0x38b2], 0xfff3
0x1ceb0:0286 a1b238         mov ax, word ptr [0x38b2]
0x1ceb0:0289 8946fe         mov word ptr [bp - 2], ax
0x1ceb0:028c 8dbef6fe       lea di, [bp - 0x10a]
0x1ceb0:0290 16             push ss
0x1ceb0:0291 57             push di
0x1ceb0:0292 c47e06         les di, ptr [bp + 6]
0x1ceb0:0295 06             push es
0x1ceb0:0296 57             push di
0x1ceb0:0297 b80200         mov ax, 2
0x1ceb0:029a 50             push ax
0x1ceb0:029b 9a6107b430     lcall 0x30b4, 0x761
0x1ceb0:02a0 bf7602         mov di, 0x276
0x1ceb0:02a3 0e             push cs
0x1ceb0:02a4 57             push di
0x1ceb0:02a5 9a2407b430     lcall 0x30b4, 0x724
0x1ceb0:02aa 7403           je 0x2af
0x1ceb0:02ac e91001         jmp 0x3bf
0x1ceb0:02af 31c0           xor ax, ax
0x1ceb0:02b1 8946f6         mov word ptr [bp - 0xa], ax
0x1ceb0:02b4 8b46f6         mov ax, word ptr [bp - 0xa]
0x1ceb0:02b7 c47e06         les di, ptr [bp + 6]
0x1ceb0:02ba 03f8           add di, ax
0x1ceb0:02bc 26803d1a       cmp byte ptr es:[di], 0x1a
0x1ceb0:02c0 740c           je 0x2ce
0x1ceb0:02c2 817ef60101     cmp word ptr [bp - 0xa], 0x101
0x1ceb0:02c7 7305           jae 0x2ce
0x1ceb0:02c9 ff46f6         inc word ptr [bp - 0xa]
0x1ceb0:02cc ebe6           jmp 0x2b4
0x1ceb0:02ce 817ef60001     cmp word ptr [bp - 0xa], 0x100
0x1ceb0:02d3 7203           jb 0x2d8
0x1ceb0:02d5 e9e700         jmp 0x3bf
0x1ceb0:02d8 c47e06         les di, ptr [bp + 6]
0x1ceb0:02db 8cc0           mov ax, es
0x1ceb0:02dd 8bd0           mov dx, ax
0x1ceb0:02df c47e06         les di, ptr [bp + 6]
0x1ceb0:02e2 89f8           mov ax, di
0x1ceb0:02e4 0346f6         add ax, word ptr [bp - 0xa]
0x1ceb0:02e7 40             inc ax
0x1ceb0:02e8 8946fa         mov word ptr [bp - 6], ax
0x1ceb0:02eb 8956fc         mov word ptr [bp - 4], dx
0x1ceb0:02ee c47efa         les di, ptr [bp - 6]
0x1ceb0:02f1 897ef2         mov word ptr [bp - 0xe], di
0x1ceb0:02f4 8c46f4         mov word ptr [bp - 0xc], es
0x1ceb0:02f7 c47ef2         les di, ptr [bp - 0xe]
0x1ceb0:02fa 26807d0801     cmp byte ptr es:[di + 8], 1
0x1ceb0:02ff 720a           jb 0x30b
0x1ceb0:0301 c47ef2         les di, ptr [bp - 0xe]
0x1ceb0:0304 26807d0a01     cmp byte ptr es:[di + 0xa], 1
0x1ceb0:0309 7603           jbe 0x30e
0x1ceb0:030b e9b100         jmp 0x3bf
0x1ceb0:030e c746f80100     mov word ptr [bp - 8], 1
0x1ceb0:0313 eb03           jmp 0x318
0x1ceb0:0315 ff46f8         inc word ptr [bp - 8]
0x1ceb0:0318 8b46f8         mov ax, word ptr [bp - 8]
0x1ceb0:031b ba0f00         mov dx, 0xf
0x1ceb0:031e f7e2           mul dx
0x1ceb0:0320 8bf8           mov di, ax
0x1ceb0:0322 81c79312       add di, 0x1293
0x1ceb0:0326 1e             push ds
0x1ceb0:0327 57             push di
0x1ceb0:0328 8dbef2fe       lea di, [bp - 0x10e]
0x1ceb0:032c 16             push ss
0x1ceb0:032d 57             push di
0x1ceb0:032e c47ef2         les di, ptr [bp - 0xe]
0x1ceb0:0331 81c70200       add di, 2
0x1ceb0:0335 06             push es
0x1ceb0:0336 57             push di
0x1ceb0:0337 b80400         mov ax, 4
0x1ceb0:033a 50             push ax
0x1ceb0:033b 9a6107b430     lcall 0x30b4, 0x761
0x1ceb0:0340 9a2407b430     lcall 0x30b4, 0x724
0x1ceb0:0345 756f           jne 0x3b6
0x1ceb0:0347 8b46f8         mov ax, word ptr [bp - 8]
0x1ceb0:034a ba0f00         mov dx, 0xf
0x1ceb0:034d f7e2           mul dx
0x1ceb0:034f 8bf8           mov di, ax
0x1ceb0:0351 81c78912       add di, 0x1289
0x1ceb0:0355 89beeefe       mov word ptr [bp - 0x112], di
0x1ceb0:0359 8c9ef0fe       mov word ptr [bp - 0x110], ds
0x1ceb0:035d c4beeefe       les di, ptr [bp - 0x112]
0x1ceb0:0361 06             push es
0x1ceb0:0362 57             push di
0x1ceb0:0363 c4beeefe       les di, ptr [bp - 0x112]
0x1ceb0:0367 26ff7508       push word ptr es:[di + 8]
0x1ceb0:036b ff1e6037       lcall [0x3760]
0x1ceb0:036f c4beeefe       les di, ptr [bp - 0x112]
0x1ceb0:0373 31c0           xor ax, ax
0x1ceb0:0375 268905         mov word ptr es:[di], ax
0x1ceb0:0378 26894502       mov word ptr es:[di + 2], ax
0x1ceb0:037c ff7608         push word ptr [bp + 8]
0x1ceb0:037f ff7606         push word ptr [bp + 6]
0x1ceb0:0382 c47ef2         les di, ptr [bp - 0xe]
0x1ceb0:0385 06             push es
0x1ceb0:0386 57             push di
0x1ceb0:0387 c47ef2         les di, ptr [bp - 0xe]
0x1ceb0:038a 81c70600       add di, 6
0x1ceb0:038e 06             push es
0x1ceb0:038f 57             push di
0x1ceb0:0390 e882fd         call 0x115
0x1ceb0:0393 c4beeefe       les di, ptr [bp - 0x112]
0x1ceb0:0397 26894504       mov word ptr es:[di + 4], ax
0x1ceb0:039b 26895506       mov word ptr es:[di + 6], dx
0x1ceb0:039f c4beeefe       les di, ptr [bp - 0x112]
0x1ceb0:03a3 31c0           xor ax, ax
0x1ceb0:03a5 26894508       mov word ptr es:[di + 8], ax
0x1ceb0:03a9 8b46f8         mov ax, word ptr [bp - 8]
0x1ceb0:03ac 8946fe         mov word ptr [bp - 2], ax
0x1ceb0:03af 31c0           xor ax, ax
0x1ceb0:03b1 a3b238         mov word ptr [0x38b2], ax
0x1ceb0:03b4 eb09           jmp 0x3bf
0x1ceb0:03b6 837ef814       cmp word ptr [bp - 8], 0x14
0x1ceb0:03ba 7403           je 0x3bf
0x1ceb0:03bc e956ff         jmp 0x315
0x1ceb0:03bf 8b46fe         mov ax, word ptr [bp - 2]
0x1ceb0:03c2 89ec           mov sp, bp
0x1ceb0:03c4 5d             pop bp
0x1ceb0:03c5 ca0400         retf 4
0x1ceb0:03c8 55             push bp ; FUNC
0x1ceb0:03c9 89e5           mov bp, sp
0x1ceb0:03cb c47e0a         les di, ptr [bp + 0xa]
0x1ceb0:03ce 06             push es
0x1ceb0:03cf 57             push di
0x1ceb0:03d0 c47e06         les di, ptr [bp + 6]
0x1ceb0:03d3 06             push es
0x1ceb0:03d4 57             push di
0x1ceb0:03d5 0e             push cs
0x1ceb0:03d6 e82212         call 0x15fb
0x1ceb0:03d9 c47e0a         les di, ptr [bp + 0xa]
0x1ceb0:03dc 26833d00       cmp word ptr es:[di], 0
0x1ceb0:03e0 7d11           jge 0x3f3
0x1ceb0:03e2 c47e0a         les di, ptr [bp + 0xa]
0x1ceb0:03e5 26c705feff     mov word ptr es:[di], 0xfffe
0x1ceb0:03ea c47e0a         les di, ptr [bp + 0xa]
0x1ceb0:03ed 268b05         mov ax, word ptr es:[di]
0x1ceb0:03f0 a3b238         mov word ptr [0x38b2], ax
0x1ceb0:03f3 89ec           mov sp, bp
0x1ceb0:03f5 5d             pop bp
0x1ceb0:03f6 ca0800         retf 8
0x1ceb0:03f9 55             push bp ; FUNC
0x1ceb0:03fa 89e5           mov bp, sp
0x1ceb0:03fc b85500         mov ax, 0x55
0x1ceb0:03ff bafb2c         mov dx, 0x2cfb
0x1ceb0:0402 a3ba38         mov word ptr [0x38ba], ax
0x1ceb0:0405 8916bc38       mov word ptr [0x38bc], dx
0x1ceb0:0409 b85500         mov ax, 0x55
0x1ceb0:040c bafb2c         mov dx, 0x2cfb
0x1ceb0:040f a3cc38         mov word ptr [0x38cc], ax
0x1ceb0:0412 8916ce38       mov word ptr [0x38ce], dx
0x1ceb0:0416 31c0           xor ax, ax
0x1ceb0:0418 a3be38         mov word ptr [0x38be], ax
0x1ceb0:041b a3c038         mov word ptr [0x38c0], ax
0x1ceb0:041e 31c0           xor ax, ax
0x1ceb0:0420 a3d038         mov word ptr [0x38d0], ax
0x1ceb0:0423 a3d238         mov word ptr [0x38d2], ax
0x1ceb0:0426 31c0           xor ax, ax
0x1ceb0:0428 a3c238         mov word ptr [0x38c2], ax
0x1ceb0:042b a3c438         mov word ptr [0x38c4], ax
0x1ceb0:042e 31c0           xor ax, ax
0x1ceb0:0430 a3c838         mov word ptr [0x38c8], ax
0x1ceb0:0433 a3ca38         mov word ptr [0x38ca], ax
0x1ceb0:0436 31c0           xor ax, ax
0x1ceb0:0438 a37a38         mov word ptr [0x387a], ax
0x1ceb0:043b a37c38         mov word ptr [0x387c], ax
0x1ceb0:043e 31c0           xor ax, ax
0x1ceb0:0440 a37e38         mov word ptr [0x387e], ax
0x1ceb0:0443 31c0           xor ax, ax
0x1ceb0:0445 a39438         mov word ptr [0x3894], ax
0x1ceb0:0448 a39638         mov word ptr [0x3896], ax
0x1ceb0:044b 31c0           xor ax, ax
0x1ceb0:044d a39838         mov word ptr [0x3898], ax
0x1ceb0:0450 c606843800     mov byte ptr [0x3884], 0
0x1ceb0:0455 c706e4380100   mov word ptr [0x38e4], 1
0x1ceb0:045b c706e6380100   mov word ptr [0x38e6], 1
0x1ceb0:0461 31c0           xor ax, ax
0x1ceb0:0463 a3e437         mov word ptr [0x37e4], ax
0x1ceb0:0466 c606e83800     mov byte ptr [0x38e8], 0
0x1ceb0:046b 89ec           mov sp, bp
0x1ceb0:046d 5d             pop bp
0x1ceb0:046e c3             ret 
0x1ceb0:046f 55             push bp ; FUNC
0x1ceb0:0470 89e5           mov bp, sp
0x1ceb0:0472 81ec0203       sub sp, 0x302
0x1ceb0:0476 c47e0e         les di, ptr [bp + 0xe]
0x1ceb0:0479 06             push es
0x1ceb0:047a 57             push di
0x1ceb0:047b 8dbefefe       lea di, [bp - 0x102]
0x1ceb0:047f 16             push ss
0x1ceb0:0480 57             push di
0x1ceb0:0481 b8ff00         mov ax, 0xff
0x1ceb0:0484 50             push ax
0x1ceb0:0485 9a4e06b430     lcall 0x30b4, 0x64e
0x1ceb0:048a c47e0a         les di, ptr [bp + 0xa]
0x1ceb0:048d 06             push es
0x1ceb0:048e 57             push di
0x1ceb0:048f 8dbefefd       lea di, [bp - 0x202]
0x1ceb0:0493 16             push ss
0x1ceb0:0494 57             push di
0x1ceb0:0495 b8ff00         mov ax, 0xff
0x1ceb0:0498 50             push ax
0x1ceb0:0499 9a4e06b430     lcall 0x30b4, 0x64e
0x1ceb0:049e c646ff00       mov byte ptr [bp - 1], 0
0x1ceb0:04a2 c706b238fdff   mov word ptr [0x38b2], 0xfffd
0x1ceb0:04a8 c47e06         les di, ptr [bp + 6]
0x1ceb0:04ab 31c0           xor ax, ax
0x1ceb0:04ad 268905         mov word ptr es:[di], ax
0x1ceb0:04b0 bf6437         mov di, 0x3764
0x1ceb0:04b3 1e             push ds
0x1ceb0:04b4 57             push di
0x1ceb0:04b5 8dbefefc       lea di, [bp - 0x302]
0x1ceb0:04b9 16             push ss
0x1ceb0:04ba 57             push di
0x1ceb0:04bb 8dbefefe       lea di, [bp - 0x102]
0x1ceb0:04bf 16             push ss
0x1ceb0:04c0 57             push di
0x1ceb0:04c1 9a3406b430     lcall 0x30b4, 0x634
0x1ceb0:04c6 8dbefefd       lea di, [bp - 0x202]
0x1ceb0:04ca 16             push ss
0x1ceb0:04cb 57             push di
0x1ceb0:04cc 9ac106b430     lcall 0x30b4, 0x6c1
0x1ceb0:04d1 9aba15b430     lcall 0x30b4, 0x15ba
0x1ceb0:04d6 bf6437         mov di, 0x3764
0x1ceb0:04d9 1e             push ds
0x1ceb0:04da 57             push di
0x1ceb0:04db b80100         mov ax, 1
0x1ceb0:04de 50             push ax
0x1ceb0:04df 9ae815b430     lcall 0x30b4, 0x15e8
0x1ceb0:04e4 9a0702b430     lcall 0x30b4, 0x207
0x1ceb0:04e9 09c0           or ax, ax
0x1ceb0:04eb 7434           je 0x521
0x1ceb0:04ed 80befefe00     cmp byte ptr [bp - 0x102], 0
0x1ceb0:04f2 7504           jne 0x4f8
0x1ceb0:04f4 eb60           jmp 0x556
0x1ceb0:04f8 bf6437         mov di, 0x3764
0x1ceb0:04fb 1e             push ds
0x1ceb0:04fc 57             push di
0x1ceb0:04fd 8dbefefd       lea di, [bp - 0x202]
0x1ceb0:0501 16             push ss
0x1ceb0:0502 57             push di
0x1ceb0:0503 9aba15b430     lcall 0x30b4, 0x15ba
0x1ceb0:0508 bf6437         mov di, 0x3764
0x1ceb0:050b 1e             push ds
0x1ceb0:050c 57             push di
0x1ceb0:050d b80100         mov ax, 1
0x1ceb0:0510 50             push ax
0x1ceb0:0511 9ae815b430     lcall 0x30b4, 0x15e8
0x1ceb0:0516 9a0702b430     lcall 0x30b4, 0x207
0x1ceb0:051b 09c0           or ax, ax
0x1ceb0:051d 7402           je 0x521
0x1ceb0:051f eb35           jmp 0x556
0x1ceb0:0521 31c0           xor ax, ax
0x1ceb0:0523 a3b238         mov word ptr [0x38b2], ax
0x1ceb0:0526 bf6437         mov di, 0x3764
0x1ceb0:0529 1e             push ds
0x1ceb0:052a 57             push di
0x1ceb0:052b 9a8217b430     lcall 0x30b4, 0x1782
0x1ceb0:0530 c47e06         les di, ptr [bp + 6]
0x1ceb0:0533 268905         mov word ptr es:[di], ax
0x1ceb0:0536 c47e06         les di, ptr [bp + 6]
0x1ceb0:0539 26813d003c     cmp word ptr es:[di], 0x3c00
0x1ceb0:053e 7612           jbe 0x552
0x1ceb0:0540 8b4604         mov ax, word ptr [bp + 4]
0x1ceb0:0543 a3b238         mov word ptr [0x38b2], ax
0x1ceb0:0546 bf6437         mov di, 0x3764
0x1ceb0:0549 1e             push ds
0x1ceb0:054a 57             push di
0x1ceb0:054b 9a6916b430     lcall 0x30b4, 0x1669
0x1ceb0:0550 eb04           jmp 0x556
0x1ceb0:0552 c646ff01       mov byte ptr [bp - 1], 1
0x1ceb0:0556 8a46ff         mov al, byte ptr [bp - 1]
0x1ceb0:0559 89ec           mov sp, bp
0x1ceb0:055b 5d             pop bp
0x1ceb0:055c c20e00         ret 0xe
0x1ceb0:0564 55             push bp ; FUNC
0x1ceb0:0565 89e5           mov bp, sp
0x1ceb0:0567 81ec0e02       sub sp, 0x20e
0x1ceb0:056b c47e04         les di, ptr [bp + 4]
0x1ceb0:056e 06             push es
0x1ceb0:056f 57             push di
0x1ceb0:0570 8dbefefe       lea di, [bp - 0x102]
0x1ceb0:0574 16             push ss
0x1ceb0:0575 57             push di
0x1ceb0:0576 b8ff00         mov ax, 0xff
0x1ceb0:0579 50             push ax
0x1ceb0:057a 9a4e06b430     lcall 0x30b4, 0x64e
0x1ceb0:057f c646ff00       mov byte ptr [bp - 1], 0
0x1ceb0:0583 8dbef2fd       lea di, [bp - 0x20e]
0x1ceb0:0587 16             push ss
0x1ceb0:0588 57             push di
0x1ceb0:0589 8b4608         mov ax, word ptr [bp + 8]
0x1ceb0:058c ba1a00         mov dx, 0x1a
0x1ceb0:058f f7e2           mul dx
0x1ceb0:0591 8bf8           mov di, ax
0x1ceb0:0593 81c77a11       add di, 0x117a
0x1ceb0:0597 1e             push ds
0x1ceb0:0598 57             push di
0x1ceb0:0599 9a3406b430     lcall 0x30b4, 0x634
0x1ceb0:059e bf5f05         mov di, 0x55f ; CSSTR[0x1d40f]='.BGI'
0x1ceb0:05a1 0e             push cs
0x1ceb0:05a2 57             push di
0x1ceb0:05a3 9ac106b430     lcall 0x30b4, 0x6c1
0x1ceb0:05a8 bff037         mov di, 0x37f0
0x1ceb0:05ab 1e             push ds
0x1ceb0:05ac 57             push di
0x1ceb0:05ad b80c00         mov ax, 0xc
0x1ceb0:05b0 50             push ax
0x1ceb0:05b1 9a4e06b430     lcall 0x30b4, 0x64e
0x1ceb0:05b6 8b4608         mov ax, word ptr [bp + 8]
0x1ceb0:05b9 ba1a00         mov dx, 0x1a
0x1ceb0:05bc f7e2           mul dx
0x1ceb0:05be 8bf8           mov di, ax
0x1ceb0:05c0 8b859011       mov ax, word ptr [di + 0x1190]
0x1ceb0:05c4 0b859211       or ax, word ptr [di + 0x1192]
0x1ceb0:05c8 742b           je 0x5f5
0x1ceb0:05ca 8b4608         mov ax, word ptr [bp + 8]
0x1ceb0:05cd ba1a00         mov dx, 0x1a
0x1ceb0:05d0 f7e2           mul dx
0x1ceb0:05d2 8bf8           mov di, ax
0x1ceb0:05d4 c4859011       les ax, ptr [di + 0x1190]
0x1ceb0:05d8 8cc2           mov dx, es
0x1ceb0:05da a3cc38         mov word ptr [0x38cc], ax
0x1ceb0:05dd 8916ce38       mov word ptr [0x38ce], dx
0x1ceb0:05e1 31c0           xor ax, ax
0x1ceb0:05e3 a3c238         mov word ptr [0x38c2], ax
0x1ceb0:05e6 a3c438         mov word ptr [0x38c4], ax
0x1ceb0:05e9 31c0           xor ax, ax
0x1ceb0:05eb a3c638         mov word ptr [0x38c6], ax
0x1ceb0:05ee c646ff01       mov byte ptr [bp - 1], 1
0x1ceb0:05f2 e9db00         jmp 0x6d0
0x1ceb0:05f5 8dbefefe       lea di, [bp - 0x102]
0x1ceb0:05f9 16             push ss
0x1ceb0:05fa 57             push di
0x1ceb0:05fb bff037         mov di, 0x37f0
0x1ceb0:05fe 1e             push ds
0x1ceb0:05ff 57             push di
0x1ceb0:0600 bfc638         mov di, 0x38c6
0x1ceb0:0603 1e             push ds
0x1ceb0:0604 57             push di
0x1ceb0:0605 b8fcff         mov ax, 0xfffc
0x1ceb0:0608 50             push ax
0x1ceb0:0609 e863fe         call 0x46f
0x1ceb0:060c 08c0           or al, al
0x1ceb0:060e 7503           jne 0x613
0x1ceb0:0610 e9bd00         jmp 0x6d0
0x1ceb0:0613 c406e613       les ax, ptr [0x13e6]
0x1ceb0:0617 8cc2           mov dx, es
0x1ceb0:0619 a35638         mov word ptr [0x3856], ax
0x1ceb0:061c 89165838       mov word ptr [0x3858], dx
0x1ceb0:0620 b8bd00         mov ax, 0xbd
0x1ceb0:0623 bafb2c         mov dx, 0x2cfb
0x1ceb0:0626 a3e613         mov word ptr [0x13e6], ax
0x1ceb0:0629 8916e813       mov word ptr [0x13e8], dx
0x1ceb0:062d bfc238         mov di, 0x38c2
0x1ceb0:0630 1e             push ds
0x1ceb0:0631 57             push di
0x1ceb0:0632 ff36c638       push word ptr [0x38c6]
0x1ceb0:0636 ff1e5c37       lcall [0x375c]
0x1ceb0:063a c4065638       les ax, ptr [0x3856]
0x1ceb0:063e 8cc2           mov dx, es
0x1ceb0:0640 a3e613         mov word ptr [0x13e6], ax
0x1ceb0:0643 8916e813       mov word ptr [0x13e8], dx
0x1ceb0:0647 a1c238         mov ax, word ptr [0x38c2]
0x1ceb0:064a 0b06c438       or ax, word ptr [0x38c4]
0x1ceb0:064e 7508           jne 0x658
0x1ceb0:0650 c706b238fbff   mov word ptr [0x38b2], 0xfffb
0x1ceb0:0656 eb78           jmp 0x6d0
0x1ceb0:0658 bf6437         mov di, 0x3764
0x1ceb0:065b 1e             push ds
0x1ceb0:065c 57             push di
0x1ceb0:065d c43ec238       les di, ptr [0x38c2]
0x1ceb0:0661 06             push es
0x1ceb0:0662 57             push di
0x1ceb0:0663 ff36c638       push word ptr [0x38c6]
0x1ceb0:0667 8dbef6fe       lea di, [bp - 0x10a]
0x1ceb0:066b 16             push ss
0x1ceb0:066c 57             push di
0x1ceb0:066d 9ad316b430     lcall 0x30b4, 0x16d3
0x1ceb0:0672 bf6437         mov di, 0x3764
0x1ceb0:0675 1e             push ds
0x1ceb0:0676 57             push di
0x1ceb0:0677 9a6916b430     lcall 0x30b4, 0x1669
0x1ceb0:067c 9a0702b430     lcall 0x30b4, 0x207
0x1ceb0:0681 09c0           or ax, ax
0x1ceb0:0683 751b           jne 0x6a0
0x1ceb0:0685 8b86f6fe       mov ax, word ptr [bp - 0x10a]
0x1ceb0:0689 3b06c638       cmp ax, word ptr [0x38c6]
0x1ceb0:068d 7511           jne 0x6a0
0x1ceb0:068f ff36c438       push word ptr [0x38c4]
0x1ceb0:0693 ff36c238       push word ptr [0x38c2]
0x1ceb0:0697 0e             push cs
0x1ceb0:0698 e8e3fa         call 0x17e
0x1ceb0:069b 3b4608         cmp ax, word ptr [bp + 8]
0x1ceb0:069e 7415           je 0x6b5
0x1ceb0:06a0 c706b238fcff   mov word ptr [0x38b2], 0xfffc
0x1ceb0:06a6 bfc238         mov di, 0x38c2
0x1ceb0:06a9 1e             push ds
0x1ceb0:06aa 57             push di
0x1ceb0:06ab ff36c638       push word ptr [0x38c6]
0x1ceb0:06af ff1e6037       lcall [0x3760]
0x1ceb0:06b3 eb1b           jmp 0x6d0
0x1ceb0:06b5 8b4608         mov ax, word ptr [bp + 8]
0x1ceb0:06b8 ba1a00         mov dx, 0x1a
0x1ceb0:06bb f7e2           mul dx
0x1ceb0:06bd 8bf8           mov di, ax
0x1ceb0:06bf c4859011       les ax, ptr [di + 0x1190]
0x1ceb0:06c3 8cc2           mov dx, es
0x1ceb0:06c5 a3cc38         mov word ptr [0x38cc], ax
0x1ceb0:06c8 8916ce38       mov word ptr [0x38ce], dx
0x1ceb0:06cc c646ff01       mov byte ptr [bp - 1], 1
0x1ceb0:06d0 8a46ff         mov al, byte ptr [bp - 1]
0x1ceb0:06d3 89ec           mov sp, bp
0x1ceb0:06d5 5d             pop bp
0x1ceb0:06d6 c20600         ret 6
0x1ceb0:06d9 55             push bp ; FUNC
0x1ceb0:06da 89e5           mov bp, sp
0x1ceb0:06dc 83ec08         sub sp, 8
0x1ceb0:06df 803ee83800     cmp byte ptr [0x38e8], 0
0x1ceb0:06e4 7504           jne 0x6ea
0x1ceb0:06e6 0e             push cs
0x1ceb0:06e7 e86bf9         call 0x55
0x1ceb0:06ea 31c0           xor ax, ax
0x1ceb0:06ec 50             push ax
0x1ceb0:06ed 31c0           xor ax, ax
0x1ceb0:06ef 50             push ax
0x1ceb0:06f0 ff365c38       push word ptr [0x385c]
0x1ceb0:06f4 ff365e38       push word ptr [0x385e]
0x1ceb0:06f8 b001           mov al, 1
0x1ceb0:06fa 50             push ax
0x1ceb0:06fb 0e             push cs
0x1ceb0:06fc e88704         call 0xb86
0x1ceb0:06ff bf1439         mov di, 0x3914
0x1ceb0:0702 1e             push ds
0x1ceb0:0703 57             push di
0x1ceb0:0704 0e             push cs
0x1ceb0:0705 e88f07         call 0xe97
0x1ceb0:0708 bf1439         mov di, 0x3914
0x1ceb0:070b 1e             push ds
0x1ceb0:070c 57             push di
0x1ceb0:070d 0e             push cs
0x1ceb0:070e e8de06         call 0xdef
0x1ceb0:0711 0e             push cs
0x1ceb0:0712 e8ee10         call 0x1803
0x1ceb0:0715 3d0100         cmp ax, 1
0x1ceb0:0718 7407           je 0x721
0x1ceb0:071a 31c0           xor ax, ax
0x1ceb0:071c 50             push ax
0x1ceb0:071d 0e             push cs
0x1ceb0:071e e89706         call 0xdb8
0x1ceb0:0721 c606da3800     mov byte ptr [0x38da], 0
0x1ceb0:0726 0e             push cs
0x1ceb0:0727 e8c910         call 0x17f3
0x1ceb0:072a 50             push ax
0x1ceb0:072b 0e             push cs
0x1ceb0:072c e8ac10         call 0x17db
0x1ceb0:072f 8d7ef8         lea di, [bp - 8]
0x1ceb0:0732 16             push ss
0x1ceb0:0733 57             push di
0x1ceb0:0734 b80800         mov ax, 8
0x1ceb0:0737 50             push ax
0x1ceb0:0738 b0ff           mov al, 0xff
0x1ceb0:073a 50             push ax
0x1ceb0:073b 9a1a18b430     lcall 0x30b4, 0x181a
0x1ceb0:0740 8d7ef8         lea di, [bp - 8]
0x1ceb0:0743 16             push ss
0x1ceb0:0744 57             push di
0x1ceb0:0745 0e             push cs
0x1ceb0:0746 e8aa10         call 0x17f3
0x1ceb0:0749 50             push ax
0x1ceb0:074a 0e             push cs
0x1ceb0:074b e8b905         call 0xd07
0x1ceb0:074e b80100         mov ax, 1
0x1ceb0:0751 50             push ax
0x1ceb0:0752 0e             push cs
0x1ceb0:0753 e89d10         call 0x17f3
0x1ceb0:0756 50             push ax
0x1ceb0:0757 0e             push cs
0x1ceb0:0758 e87f05         call 0xcda
0x1ceb0:075b 31c0           xor ax, ax
0x1ceb0:075d 50             push ax
0x1ceb0:075e 31c0           xor ax, ax
0x1ceb0:0760 50             push ax
0x1ceb0:0761 b80100         mov ax, 1
0x1ceb0:0764 50             push ax
0x1ceb0:0765 0e             push cs
0x1ceb0:0766 e83505         call 0xc9e
0x1ceb0:0769 31c0           xor ax, ax
0x1ceb0:076b 50             push ax
0x1ceb0:076c 31c0           xor ax, ax
0x1ceb0:076e 50             push ax
0x1ceb0:076f b80100         mov ax, 1
0x1ceb0:0772 50             push ax
0x1ceb0:0773 0e             push cs
0x1ceb0:0774 e87408         call 0xfeb
0x1ceb0:0777 31c0           xor ax, ax
0x1ceb0:0779 50             push ax
0x1ceb0:077a b80200         mov ax, 2
0x1ceb0:077d 50             push ax
0x1ceb0:077e 0e             push cs
0x1ceb0:077f e82508         call 0xfa7
0x1ceb0:0782 31c0           xor ax, ax
0x1ceb0:0784 50             push ax
0x1ceb0:0785 0e             push cs
0x1ceb0:0786 e8780d         call 0x1501
0x1ceb0:0789 31c0           xor ax, ax
0x1ceb0:078b 50             push ax
0x1ceb0:078c 31c0           xor ax, ax
0x1ceb0:078e 50             push ax
0x1ceb0:078f 0e             push cs
0x1ceb0:0790 e8ec04         call 0xc7f
0x1ceb0:0793 89ec           mov sp, bp
0x1ceb0:0795 5d             pop bp
0x1ceb0:0796 cb             retf 
0x1ceb0:0799 55             push bp ; FUNC
0x1ceb0:079a 89e5           mov bp, sp
0x1ceb0:079c 81ec0802       sub sp, 0x208
0x1ceb0:07a0 c47e06         les di, ptr [bp + 6]
0x1ceb0:07a3 06             push es
0x1ceb0:07a4 57             push di
0x1ceb0:07a5 8dbe00ff       lea di, [bp - 0x100]
0x1ceb0:07a9 16             push ss
0x1ceb0:07aa 57             push di
0x1ceb0:07ab b8ff00         mov ax, 0xff
0x1ceb0:07ae 50             push ax
0x1ceb0:07af 9a4e06b430     lcall 0x30b4, 0x64e
0x1ceb0:07b4 b81c1c         mov ax, 0x1c1c
0x1ceb0:07b7 bafb2c         mov dx, 0x2cfb
0x1ceb0:07ba a3ba38         mov word ptr [0x38ba], ax
0x1ceb0:07bd 8916bc38       mov word ptr [0x38bc], dx
0x1ceb0:07c1 ff36bc38       push word ptr [0x38bc]
0x1ceb0:07c5 ff36ba38       push word ptr [0x38ba]
0x1ceb0:07c9 c43eba38       les di, ptr [0x38ba]
0x1ceb0:07cd 06             push es
0x1ceb0:07ce 57             push di
0x1ceb0:07cf c43eba38       les di, ptr [0x38ba]
0x1ceb0:07d3 81c70200       add di, 2
0x1ceb0:07d7 06             push es
0x1ceb0:07d8 57             push di
0x1ceb0:07d9 e839f9         call 0x115
0x1ceb0:07dc a3ba38         mov word ptr [0x38ba], ax
0x1ceb0:07df 8916bc38       mov word ptr [0x38bc], dx
0x1ceb0:07e3 c686f9fe00     mov byte ptr [bp - 0x107], 0
0x1ceb0:07e8 c47e0e         les di, ptr [bp + 0xe]
0x1ceb0:07eb 26833d00       cmp word ptr es:[di], 0
0x1ceb0:07ef 7403           je 0x7f4
0x1ceb0:07f1 e97f00         jmp 0x873
0x1ceb0:07f4 31c0           xor ax, ax
0x1ceb0:07f6 8986fcfe       mov word ptr [bp - 0x104], ax
0x1ceb0:07fa c786fafeffff   mov word ptr [bp - 0x106], 0xffff
0x1ceb0:0800 8b86fcfe       mov ax, word ptr [bp - 0x104]
0x1ceb0:0804 3b065238       cmp ax, word ptr [0x3852]
0x1ceb0:0808 7d69           jge 0x873
0x1ceb0:080a 83befafe00     cmp word ptr [bp - 0x106], 0
0x1ceb0:080f 7d62           jge 0x873
0x1ceb0:0811 8b86fcfe       mov ax, word ptr [bp - 0x104]
0x1ceb0:0815 ba1a00         mov dx, 0x1a
0x1ceb0:0818 f7e2           mul dx
0x1ceb0:081a 8bf8           mov di, ax
0x1ceb0:081c 8b858c11       mov ax, word ptr [di + 0x118c]
0x1ceb0:0820 0b858e11       or ax, word ptr [di + 0x118e]
0x1ceb0:0824 7447           je 0x86d
0x1ceb0:0826 8b86fcfe       mov ax, word ptr [bp - 0x104]
0x1ceb0:082a ba1a00         mov dx, 0x1a
0x1ceb0:082d f7e2           mul dx
0x1ceb0:082f 8bf8           mov di, ax
0x1ceb0:0831 c4858c11       les ax, ptr [di + 0x118c]
0x1ceb0:0835 8cc2           mov dx, es
0x1ceb0:0837 a33039         mov word ptr [0x3930], ax
0x1ceb0:083a 89163239       mov word ptr [0x3932], dx
0x1ceb0:083e ff1e3039       lcall [0x3930]
0x1ceb0:0842 8986fafe       mov word ptr [bp - 0x106], ax
0x1ceb0:0846 83befafe00     cmp word ptr [bp - 0x106], 0
0x1ceb0:084b 7c20           jl 0x86d
0x1ceb0:084d 8b86fcfe       mov ax, word ptr [bp - 0x104]
0x1ceb0:0851 a3ae38         mov word ptr [0x38ae], ax
0x1ceb0:0854 8b86fcfe       mov ax, word ptr [bp - 0x104]
0x1ceb0:0858 c47e0e         les di, ptr [bp + 0xe]
0x1ceb0:085b 268905         mov word ptr es:[di], ax
0x1ceb0:085e 8b86fafe       mov ax, word ptr [bp - 0x106]
0x1ceb0:0862 c47e0a         les di, ptr [bp + 0xa]
0x1ceb0:0865 268905         mov word ptr es:[di], ax
0x1ceb0:0868 c686f9fe01     mov byte ptr [bp - 0x107], 1
0x1ceb0:086d ff86fcfe       inc word ptr [bp - 0x104]
0x1ceb0:0871 eb8d           jmp 0x800
0x1ceb0:0873 80bef9fe00     cmp byte ptr [bp - 0x107], 0
0x1ceb0:0878 7515           jne 0x88f
0x1ceb0:087a bfae38         mov di, 0x38ae
0x1ceb0:087d 1e             push ds
0x1ceb0:087e 57             push di
0x1ceb0:087f c47e0e         les di, ptr [bp + 0xe]
0x1ceb0:0882 06             push es
0x1ceb0:0883 57             push di
0x1ceb0:0884 c47e0a         les di, ptr [bp + 0xa]
0x1ceb0:0887 06             push es
0x1ceb0:0888 57             push di
0x1ceb0:0889 0e             push cs
0x1ceb0:088a e8160d         call 0x15a3
0x1ceb0:088d eb29           jmp 0x8b8
0x1ceb0:088f a1ae38         mov ax, word ptr [0x38ae]
0x1ceb0:0892 8986fcfe       mov word ptr [bp - 0x104], ax
0x1ceb0:0896 c47e0e         les di, ptr [bp + 0xe]
0x1ceb0:0899 268b05         mov ax, word ptr es:[di]
0x1ceb0:089c 058000         add ax, 0x80
0x1ceb0:089f 8986fafe       mov word ptr [bp - 0x106], ax
0x1ceb0:08a3 8dbefcfe       lea di, [bp - 0x104]
0x1ceb0:08a7 16             push ss
0x1ceb0:08a8 57             push di
0x1ceb0:08a9 8dbefafe       lea di, [bp - 0x106]
0x1ceb0:08ad 16             push ss
0x1ceb0:08ae 57             push di
0x1ceb0:08af c47e0a         les di, ptr [bp + 0xa]
0x1ceb0:08b2 06             push es
0x1ceb0:08b3 57             push di
0x1ceb0:08b4 0e             push cs
0x1ceb0:08b5 e8eb0c         call 0x15a3
0x1ceb0:08b8 c47e0e         les di, ptr [bp + 0xe]
0x1ceb0:08bb 26833d00       cmp word ptr es:[di], 0
0x1ceb0:08bf 7d14           jge 0x8d5
0x1ceb0:08c1 c706b238feff   mov word ptr [0x38b2], 0xfffe
0x1ceb0:08c7 c47e0e         les di, ptr [bp + 0xe]
0x1ceb0:08ca 26c705feff     mov word ptr es:[di], 0xfffe
0x1ceb0:08cf e827fb         call 0x3f9
0x1ceb0:08d2 e99a01         jmp 0xa6f
0x1ceb0:08d5 c47e0a         les di, ptr [bp + 0xa]
0x1ceb0:08d8 268b05         mov ax, word ptr es:[di]
0x1ceb0:08db a3b038         mov word ptr [0x38b0], ax
0x1ceb0:08de 8dbe00ff       lea di, [bp - 0x100]
0x1ceb0:08e2 16             push ss
0x1ceb0:08e3 57             push di
0x1ceb0:08e4 bffe37         mov di, 0x37fe
0x1ceb0:08e7 1e             push ds
0x1ceb0:08e8 57             push di
0x1ceb0:08e9 b85000         mov ax, 0x50
0x1ceb0:08ec 50             push ax
0x1ceb0:08ed 9a4e06b430     lcall 0x30b4, 0x64e
0x1ceb0:08f2 803efe3700     cmp byte ptr [0x37fe], 0
0x1ceb0:08f7 7446           je 0x93f
0x1ceb0:08f9 a0fe37         mov al, byte ptr [0x37fe]
0x1ceb0:08fc 30e4           xor ah, ah
0x1ceb0:08fe 8bf8           mov di, ax
0x1ceb0:0900 8a85fe37       mov al, byte ptr [di + 0x37fe]
0x1ceb0:0904 8886fffe       mov byte ptr [bp - 0x101], al
0x1ceb0:0908 80befffe3a     cmp byte ptr [bp - 0x101], 0x3a
0x1ceb0:090d 7430           je 0x93f
0x1ceb0:090f 80befffe5c     cmp byte ptr [bp - 0x101], 0x5c
0x1ceb0:0914 7429           je 0x93f
0x1ceb0:0916 8dbef8fd       lea di, [bp - 0x208]
0x1ceb0:091a 16             push ss
0x1ceb0:091b 57             push di
0x1ceb0:091c 8dbe00ff       lea di, [bp - 0x100]
0x1ceb0:0920 16             push ss
0x1ceb0:0921 57             push di
0x1ceb0:0922 9a3406b430     lcall 0x30b4, 0x634
0x1ceb0:0927 bf9707         mov di, 0x797
0x1ceb0:092a 0e             push cs
0x1ceb0:092b 57             push di
0x1ceb0:092c 9ac106b430     lcall 0x30b4, 0x6c1
0x1ceb0:0931 bffe37         mov di, 0x37fe
0x1ceb0:0934 1e             push ds
0x1ceb0:0935 57             push di
0x1ceb0:0936 b85000         mov ax, 0x50
0x1ceb0:0939 50             push ax
0x1ceb0:093a 9a4e06b430     lcall 0x30b4, 0x64e
0x1ceb0:093f ff36ae38       push word ptr [0x38ae]
0x1ceb0:0943 bffe37         mov di, 0x37fe
0x1ceb0:0946 1e             push ds
0x1ceb0:0947 57             push di
0x1ceb0:0948 e819fc         call 0x564
0x1ceb0:094b 08c0           or al, al
0x1ceb0:094d 750f           jne 0x95e
0x1ceb0:094f a1b238         mov ax, word ptr [0x38b2]
0x1ceb0:0952 c47e0e         les di, ptr [bp + 0xe]
0x1ceb0:0955 268905         mov word ptr es:[di], ax
0x1ceb0:0958 e89efa         call 0x3f9
0x1ceb0:095b e91101         jmp 0xa6f
0x1ceb0:095e bf6e38         mov di, 0x386e
0x1ceb0:0961 1e             push ds
0x1ceb0:0962 57             push di
0x1ceb0:0963 b83f00         mov ax, 0x3f
0x1ceb0:0966 50             push ax
0x1ceb0:0967 b000           mov al, 0
0x1ceb0:0969 50             push ax
0x1ceb0:096a 9a1a18b430     lcall 0x30b4, 0x181a
0x1ceb0:096f c406e613       les ax, ptr [0x13e6]
0x1ceb0:0973 8cc2           mov dx, es
0x1ceb0:0975 a35638         mov word ptr [0x3856], ax
0x1ceb0:0978 89165838       mov word ptr [0x3858], dx
0x1ceb0:097c b8bd00         mov ax, 0xbd
0x1ceb0:097f bafb2c         mov dx, 0x2cfb
0x1ceb0:0982 a3e613         mov word ptr [0x13e6], ax
0x1ceb0:0985 8916e813       mov word ptr [0x13e8], dx
0x1ceb0:0989 bf7a38         mov di, 0x387a
0x1ceb0:098c 1e             push ds
0x1ceb0:098d 57             push di
0x1ceb0:098e ff365038       push word ptr [0x3850]
0x1ceb0:0992 ff1e5c37       lcall [0x375c]
0x1ceb0:0996 c4065638       les ax, ptr [0x3856]
0x1ceb0:099a 8cc2           mov dx, es
0x1ceb0:099c a3e613         mov word ptr [0x13e6], ax
0x1ceb0:099f 8916e813       mov word ptr [0x13e8], dx
0x1ceb0:09a3 a17a38         mov ax, word ptr [0x387a]
0x1ceb0:09a6 0b067c38       or ax, word ptr [0x387c]
0x1ceb0:09aa 7521           jne 0x9cd
0x1ceb0:09ac c706b238fbff   mov word ptr [0x38b2], 0xfffb
0x1ceb0:09b2 c47e0e         les di, ptr [bp + 0xe]
0x1ceb0:09b5 26c705fbff     mov word ptr es:[di], 0xfffb
0x1ceb0:09ba bfc238         mov di, 0x38c2
0x1ceb0:09bd 1e             push ds
0x1ceb0:09be 57             push di
0x1ceb0:09bf ff36c638       push word ptr [0x38c6]
0x1ceb0:09c3 ff1e6037       lcall [0x3760]
0x1ceb0:09c7 e82ffa         call 0x3f9
0x1ceb0:09ca e9a200         jmp 0xa6f
0x1ceb0:09cd c6066f3800     mov byte ptr [0x386f], 0
0x1ceb0:09d2 c606843800     mov byte ptr [0x3884], 0
0x1ceb0:09d7 c4067a38       les ax, ptr [0x387a]
0x1ceb0:09db 8cc2           mov dx, es
0x1ceb0:09dd a3c838         mov word ptr [0x38c8], ax
0x1ceb0:09e0 8916ca38       mov word ptr [0x38ca], dx
0x1ceb0:09e4 a15038         mov ax, word ptr [0x3850]
0x1ceb0:09e7 a37e38         mov word ptr [0x387e], ax
0x1ceb0:09ea c4067a38       les ax, ptr [0x387a]
0x1ceb0:09ee 8cc2           mov dx, es
0x1ceb0:09f0 a39438         mov word ptr [0x3894], ax
0x1ceb0:09f3 89169638       mov word ptr [0x3896], dx
0x1ceb0:09f7 a15038         mov ax, word ptr [0x3850]
0x1ceb0:09fa a39838         mov word ptr [0x3898], ax
0x1ceb0:09fd b8b238         mov ax, 0x38b2
0x1ceb0:0a00 8cda           mov dx, ds
0x1ceb0:0a02 a38838         mov word ptr [0x3888], ax
0x1ceb0:0a05 89168a38       mov word ptr [0x388a], dx
0x1ceb0:0a09 b86e38         mov ax, 0x386e
0x1ceb0:0a0c 8cda           mov dx, ds
0x1ceb0:0a0e 52             push dx
0x1ceb0:0a0f 50             push ax
0x1ceb0:0a10 0e             push cs
0x1ceb0:0a11 e8f209         call 0x1406
0x1ceb0:0a14 a1d438         mov ax, word ptr [0x38d4]
0x1ceb0:0a17 8b16d638       mov dx, word ptr [0x38d6]
0x1ceb0:0a1b 89c7           mov di, ax
0x1ceb0:0a1d 8ec2           mov es, dx
0x1ceb0:0a1f 06             push es
0x1ceb0:0a20 57             push di
0x1ceb0:0a21 bf5a38         mov di, 0x385a
0x1ceb0:0a24 1e             push ds
0x1ceb0:0a25 57             push di
0x1ceb0:0a26 b81300         mov ax, 0x13
0x1ceb0:0a29 50             push ax
0x1ceb0:0a2a 9af717b430     lcall 0x30b4, 0x17f7
0x1ceb0:0a2f b86e38         mov ax, 0x386e
0x1ceb0:0a32 8cda           mov dx, ds
0x1ceb0:0a34 52             push dx
0x1ceb0:0a35 50             push ax
0x1ceb0:0a36 0e             push cs
0x1ceb0:0a37 e8170c         call 0x1651
0x1ceb0:0a3a 803e5a3800     cmp byte ptr [0x385a], 0
0x1ceb0:0a3f 740d           je 0xa4e
0x1ceb0:0a41 a05a38         mov al, byte ptr [0x385a]
0x1ceb0:0a44 30e4           xor ah, ah
0x1ceb0:0a46 a3b238         mov word ptr [0x38b2], ax
0x1ceb0:0a49 e8adf9         call 0x3f9
0x1ceb0:0a4c eb21           jmp 0xa6f
0x1ceb0:0a4e 0e             push cs
0x1ceb0:0a4f e8ea0d         call 0x183c
0x1ceb0:0a52 a3e238         mov word ptr [0x38e2], ax
0x1ceb0:0a55 a16838         mov ax, word ptr [0x3868]
0x1ceb0:0a58 a3e438         mov word ptr [0x38e4], ax
0x1ceb0:0a5b c706e6381027   mov word ptr [0x38e6], 0x2710
0x1ceb0:0a61 c606e83801     mov byte ptr [0x38e8], 1
0x1ceb0:0a66 0e             push cs
0x1ceb0:0a67 e86ffc         call 0x6d9
0x1ceb0:0a6a 31c0           xor ax, ax
0x1ceb0:0a6c a3b238         mov word ptr [0x38b2], ax
0x1ceb0:0a6f 89ec           mov sp, bp
0x1ceb0:0a71 5d             pop bp
0x1ceb0:0a72 ca0c00         retf 0xc
0x1ceb0:0a75 55             push bp ; FUNC
0x1ceb0:0a76 89e5           mov bp, sp
0x1ceb0:0a78 0e             push cs
0x1ceb0:0a79 e8190a         call 0x1495
0x1ceb0:0a7c a1be38         mov ax, word ptr [0x38be]
0x1ceb0:0a7f 0b06c038       or ax, word ptr [0x38c0]
0x1ceb0:0a83 751a           jne 0xa9f
0x1ceb0:0a85 c406ba38       les ax, ptr [0x38ba]
0x1ceb0:0a89 8cc2           mov dx, es
0x1ceb0:0a8b a3be38         mov word ptr [0x38be], ax
0x1ceb0:0a8e 8916c038       mov word ptr [0x38c0], dx
0x1ceb0:0a92 b85500         mov ax, 0x55
0x1ceb0:0a95 bafb2c         mov dx, 0x2cfb
0x1ceb0:0a98 a3ba38         mov word ptr [0x38ba], ax
0x1ceb0:0a9b 8916bc38       mov word ptr [0x38bc], dx
0x1ceb0:0a9f 89ec           mov sp, bp
0x1ceb0:0aa1 5d             pop bp
0x1ceb0:0aa2 cb             retf 
0x1ceb0:0aa3 55             push bp ; FUNC
0x1ceb0:0aa4 89e5           mov bp, sp
0x1ceb0:0aa6 83ec06         sub sp, 6
0x1ceb0:0aa9 803ee83800     cmp byte ptr [0x38e8], 0
0x1ceb0:0aae 7509           jne 0xab9
0x1ceb0:0ab0 c706b238ffff   mov word ptr [0x38b2], 0xffff
0x1ceb0:0ab6 e9b400         jmp 0xb6d
0x1ceb0:0ab9 0e             push cs
0x1ceb0:0aba e8b8ff         call 0xa75
0x1ceb0:0abd bfc838         mov di, 0x38c8
0x1ceb0:0ac0 1e             push ds
0x1ceb0:0ac1 57             push di
0x1ceb0:0ac2 ff365038       push word ptr [0x3850]
0x1ceb0:0ac6 ff1e6037       lcall [0x3760]
0x1ceb0:0aca a1c238         mov ax, word ptr [0x38c2]
0x1ceb0:0acd 0b06c438       or ax, word ptr [0x38c4]
0x1ceb0:0ad1 7414           je 0xae7
0x1ceb0:0ad3 a1ae38         mov ax, word ptr [0x38ae]
0x1ceb0:0ad6 ba1a00         mov dx, 0x1a
0x1ceb0:0ad9 f7e2           mul dx
0x1ceb0:0adb 8bf8           mov di, ax
0x1ceb0:0add 31c0           xor ax, ax
0x1ceb0:0adf 89859011       mov word ptr [di + 0x1190], ax
0x1ceb0:0ae3 89859211       mov word ptr [di + 0x1192], ax
0x1ceb0:0ae7 bfc238         mov di, 0x38c2
0x1ceb0:0aea 1e             push ds
0x1ceb0:0aeb 57             push di
0x1ceb0:0aec ff36c638       push word ptr [0x38c6]
0x1ceb0:0af0 ff1e6037       lcall [0x3760]
0x1ceb0:0af4 e802f9         call 0x3f9
0x1ceb0:0af7 c746fe0100     mov word ptr [bp - 2], 1
0x1ceb0:0afc eb03           jmp 0xb01
0x1ceb0:0afe ff46fe         inc word ptr [bp - 2]
0x1ceb0:0b01 8b46fe         mov ax, word ptr [bp - 2]
0x1ceb0:0b04 ba0f00         mov dx, 0xf
0x1ceb0:0b07 f7e2           mul dx
0x1ceb0:0b09 8bf8           mov di, ax
0x1ceb0:0b0b 81c78912       add di, 0x1289
0x1ceb0:0b0f 897efa         mov word ptr [bp - 6], di
0x1ceb0:0b12 8c5efc         mov word ptr [bp - 4], ds
0x1ceb0:0b15 c47efa         les di, ptr [bp - 6]
0x1ceb0:0b18 26807d0a00     cmp byte ptr es:[di + 0xa], 0
0x1ceb0:0b1d 7448           je 0xb67
0x1ceb0:0b1f c47efa         les di, ptr [bp - 6]
0x1ceb0:0b22 26837d0800     cmp word ptr es:[di + 8], 0
0x1ceb0:0b27 743e           je 0xb67
0x1ceb0:0b29 c47efa         les di, ptr [bp - 6]
0x1ceb0:0b2c 268b05         mov ax, word ptr es:[di]
0x1ceb0:0b2f 260b4502       or ax, word ptr es:[di + 2]
0x1ceb0:0b33 7432           je 0xb67
0x1ceb0:0b35 c47efa         les di, ptr [bp - 6]
0x1ceb0:0b38 06             push es
0x1ceb0:0b39 57             push di
0x1ceb0:0b3a c47efa         les di, ptr [bp - 6]
0x1ceb0:0b3d 26ff7508       push word ptr es:[di + 8]
0x1ceb0:0b41 ff1e6037       lcall [0x3760]
0x1ceb0:0b45 c47efa         les di, ptr [bp - 6]
0x1ceb0:0b48 31c0           xor ax, ax
0x1ceb0:0b4a 26894508       mov word ptr es:[di + 8], ax
0x1ceb0:0b4e c47efa         les di, ptr [bp - 6]
0x1ceb0:0b51 31c0           xor ax, ax
0x1ceb0:0b53 268905         mov word ptr es:[di], ax
0x1ceb0:0b56 26894502       mov word ptr es:[di + 2], ax
0x1ceb0:0b5a c47efa         les di, ptr [bp - 6]
0x1ceb0:0b5d 31c0           xor ax, ax
0x1ceb0:0b5f 26894504       mov word ptr es:[di + 4], ax
0x1ceb0:0b63 26894506       mov word ptr es:[di + 6], ax
0x1ceb0:0b67 837efe14       cmp word ptr [bp - 2], 0x14
0x1ceb0:0b6b 7591           jne 0xafe
0x1ceb0:0b6d 89ec           mov sp, bp
0x1ceb0:0b6f 5d             pop bp
0x1ceb0:0b70 cb             retf 
0x1ceb0:0b71 55             push bp ; FUNC
0x1ceb0:0b72 89e5           mov bp, sp
0x1ceb0:0b74 0e             push cs
0x1ceb0:0b75 e8f50a         call 0x166d
0x1ceb0:0b78 31c0           xor ax, ax
0x1ceb0:0b7a 50             push ax
0x1ceb0:0b7b 31c0           xor ax, ax
0x1ceb0:0b7d 50             push ax
0x1ceb0:0b7e 0e             push cs
0x1ceb0:0b7f e8fd00         call 0xc7f
0x1ceb0:0b82 89ec           mov sp, bp
0x1ceb0:0b84 5d             pop bp
0x1ceb0:0b85 cb             retf 
0x1ceb0:0b86 55             push bp ; FUNC
0x1ceb0:0b87 89e5           mov bp, sp
0x1ceb0:0b89 837e0e00       cmp word ptr [bp + 0xe], 0
0x1ceb0:0b8d 7c44           jl 0xbd3
0x1ceb0:0b8f 837e0c00       cmp word ptr [bp + 0xc], 0
0x1ceb0:0b93 7c3e           jl 0xbd3
0x1ceb0:0b95 a15c38         mov ax, word ptr [0x385c]
0x1ceb0:0b98 31d2           xor dx, dx
0x1ceb0:0b9a 8bc8           mov cx, ax
0x1ceb0:0b9c 8bda           mov bx, dx
0x1ceb0:0b9e 8b460a         mov ax, word ptr [bp + 0xa]
0x1ceb0:0ba1 99             cdq 
0x1ceb0:0ba2 3bd3           cmp dx, bx
0x1ceb0:0ba4 7f2d           jg 0xbd3
0x1ceb0:0ba6 7c04           jl 0xbac
0x1ceb0:0ba8 3bc1           cmp ax, cx
0x1ceb0:0baa 7727           ja 0xbd3
0x1ceb0:0bac a15e38         mov ax, word ptr [0x385e]
0x1ceb0:0baf 31d2           xor dx, dx
0x1ceb0:0bb1 8bc8           mov cx, ax
0x1ceb0:0bb3 8bda           mov bx, dx
0x1ceb0:0bb5 8b4608         mov ax, word ptr [bp + 8]
0x1ceb0:0bb8 99             cdq 
0x1ceb0:0bb9 3bd3           cmp dx, bx
0x1ceb0:0bbb 7f16           jg 0xbd3
0x1ceb0:0bbd 7c04           jl 0xbc3
0x1ceb0:0bbf 3bc1           cmp ax, cx
0x1ceb0:0bc1 7710           ja 0xbd3
0x1ceb0:0bc3 8b460a         mov ax, word ptr [bp + 0xa]
0x1ceb0:0bc6 3b460e         cmp ax, word ptr [bp + 0xe]
0x1ceb0:0bc9 7c08           jl 0xbd3
0x1ceb0:0bcb 8b4608         mov ax, word ptr [bp + 8]
0x1ceb0:0bce 3b460c         cmp ax, word ptr [bp + 0xc]
0x1ceb0:0bd1 7d08           jge 0xbdb
0x1ceb0:0bd3 c706b238f5ff   mov word ptr [0x38b2], 0xfff5
0x1ceb0:0bd9 eb3c           jmp 0xc17
0x1ceb0:0bdb 8b460e         mov ax, word ptr [bp + 0xe]
0x1ceb0:0bde a3ec38         mov word ptr [0x38ec], ax
0x1ceb0:0be1 8b460c         mov ax, word ptr [bp + 0xc]
0x1ceb0:0be4 a3ee38         mov word ptr [0x38ee], ax
0x1ceb0:0be7 8b460a         mov ax, word ptr [bp + 0xa]
0x1ceb0:0bea a3f038         mov word ptr [0x38f0], ax
0x1ceb0:0bed 8b4608         mov ax, word ptr [bp + 8]
0x1ceb0:0bf0 a3f238         mov word ptr [0x38f2], ax
0x1ceb0:0bf3 8a4606         mov al, byte ptr [bp + 6]
0x1ceb0:0bf6 a2f438         mov byte ptr [0x38f4], al
0x1ceb0:0bf9 ff760e         push word ptr [bp + 0xe]
0x1ceb0:0bfc ff760c         push word ptr [bp + 0xc]
0x1ceb0:0bff ff760a         push word ptr [bp + 0xa]
0x1ceb0:0c02 ff7608         push word ptr [bp + 8]
0x1ceb0:0c05 8a4606         mov al, byte ptr [bp + 6]
0x1ceb0:0c08 50             push ax
0x1ceb0:0c09 0e             push cs
0x1ceb0:0c0a e83908         call 0x1446
0x1ceb0:0c0d 31c0           xor ax, ax
0x1ceb0:0c0f 50             push ax
0x1ceb0:0c10 31c0           xor ax, ax
0x1ceb0:0c12 50             push ax
0x1ceb0:0c13 0e             push cs
0x1ceb0:0c14 e86800         call 0xc7f
0x1ceb0:0c17 89ec           mov sp, bp
0x1ceb0:0c19 5d             pop bp
0x1ceb0:0c1a ca0a00         retf 0xa
0x1ceb0:0c1d 55             push bp ; FUNC
0x1ceb0:0c1e 89e5           mov bp, sp
0x1ceb0:0c20 83ec04         sub sp, 4
0x1ceb0:0c23 c406fc38       les ax, ptr [0x38fc]
0x1ceb0:0c27 8cc2           mov dx, es
0x1ceb0:0c29 8946fc         mov word ptr [bp - 4], ax
0x1ceb0:0c2c 8956fe         mov word ptr [bp - 2], dx
0x1ceb0:0c2f 31c0           xor ax, ax
0x1ceb0:0c31 50             push ax
0x1ceb0:0c32 31c0           xor ax, ax
0x1ceb0:0c34 50             push ax
0x1ceb0:0c35 0e             push cs
0x1ceb0:0c36 e8a100         call 0xcda
0x1ceb0:0c39 31c0           xor ax, ax
0x1ceb0:0c3b 50             push ax
0x1ceb0:0c3c 31c0           xor ax, ax
0x1ceb0:0c3e 50             push ax
0x1ceb0:0c3f a1f038         mov ax, word ptr [0x38f0]
0x1ceb0:0c42 2b06ec38       sub ax, word ptr [0x38ec]
0x1ceb0:0c46 50             push ax
0x1ceb0:0c47 a1f238         mov ax, word ptr [0x38f2]
0x1ceb0:0c4a 2b06ee38       sub ax, word ptr [0x38ee]
0x1ceb0:0c4e 50             push ax
0x1ceb0:0c4f 0e             push cs
0x1ceb0:0c50 e8960a         call 0x16e9
0x1ceb0:0c53 837efc0c       cmp word ptr [bp - 4], 0xc
0x1ceb0:0c57 750e           jne 0xc67
0x1ceb0:0c59 bf0039         mov di, 0x3900
0x1ceb0:0c5c 1e             push ds
0x1ceb0:0c5d 57             push di
0x1ceb0:0c5e ff76fe         push word ptr [bp - 2]
0x1ceb0:0c61 0e             push cs
0x1ceb0:0c62 e8a200         call 0xd07
0x1ceb0:0c65 eb0a           jmp 0xc71
0x1ceb0:0c67 ff76fc         push word ptr [bp - 4]
0x1ceb0:0c6a ff76fe         push word ptr [bp - 2]
0x1ceb0:0c6d 0e             push cs
0x1ceb0:0c6e e86900         call 0xcda
0x1ceb0:0c71 31c0           xor ax, ax
0x1ceb0:0c73 50             push ax
0x1ceb0:0c74 31c0           xor ax, ax
0x1ceb0:0c76 50             push ax
0x1ceb0:0c77 0e             push cs
0x1ceb0:0c78 e80400         call 0xc7f
0x1ceb0:0c7b 89ec           mov sp, bp
0x1ceb0:0c7d 5d             pop bp
0x1ceb0:0c7e cb             retf 
0x1ceb0:0c7f 55             push bp ; FUNC
0x1ceb0:0c80 89e5           mov bp, sp
0x1ceb0:0c82 ff7608         push word ptr [bp + 8]
0x1ceb0:0c85 ff7606         push word ptr [bp + 6]
0x1ceb0:0c88 0e             push cs
0x1ceb0:0c89 e8ed09         call 0x1679
0x1ceb0:0c8c 8b4608         mov ax, word ptr [bp + 8]
0x1ceb0:0c8f a3de38         mov word ptr [0x38de], ax
0x1ceb0:0c92 8b4606         mov ax, word ptr [bp + 6]
0x1ceb0:0c95 a3e038         mov word ptr [0x38e0], ax
0x1ceb0:0c98 89ec           mov sp, bp
0x1ceb0:0c9a 5d             pop bp
0x1ceb0:0c9b ca0400         retf 4
0x1ceb0:0c9e 55             push bp ; FUNC
0x1ceb0:0c9f 89e5           mov bp, sp
0x1ceb0:0ca1 837e0a04       cmp word ptr [bp + 0xa], 4
0x1ceb0:0ca5 7706           ja 0xcad
0x1ceb0:0ca7 837e0603       cmp word ptr [bp + 6], 3
0x1ceb0:0cab 7608           jbe 0xcb5
0x1ceb0:0cad c706b238f5ff   mov word ptr [0x38b2], 0xfff5
0x1ceb0:0cb3 eb1f           jmp 0xcd4
0x1ceb0:0cb5 8b460a         mov ax, word ptr [bp + 0xa]
0x1ceb0:0cb8 a3f638         mov word ptr [0x38f6], ax
0x1ceb0:0cbb 8b4608         mov ax, word ptr [bp + 8]
0x1ceb0:0cbe a3f838         mov word ptr [0x38f8], ax
0x1ceb0:0cc1 8b4606         mov ax, word ptr [bp + 6]
0x1ceb0:0cc4 a3fa38         mov word ptr [0x38fa], ax
0x1ceb0:0cc7 ff760a         push word ptr [bp + 0xa]
0x1ceb0:0cca ff7608         push word ptr [bp + 8]
0x1ceb0:0ccd ff7606         push word ptr [bp + 6]
0x1ceb0:0cd0 0e             push cs
0x1ceb0:0cd1 e8d40b         call 0x18a8
0x1ceb0:0cd4 89ec           mov sp, bp
0x1ceb0:0cd6 5d             pop bp
0x1ceb0:0cd7 ca0600         retf 6
0x1ceb0:0cda 55             push bp ; FUNC
0x1ceb0:0cdb 89e5           mov bp, sp
0x1ceb0:0cdd 837e080b       cmp word ptr [bp + 8], 0xb
0x1ceb0:0ce1 7608           jbe 0xceb
0x1ceb0:0ce3 c706b238f5ff   mov word ptr [0x38b2], 0xfff5
0x1ceb0:0ce9 eb16           jmp 0xd01
0x1ceb0:0ceb 8b4608         mov ax, word ptr [bp + 8]
0x1ceb0:0cee a3fc38         mov word ptr [0x38fc], ax
0x1ceb0:0cf1 8b4606         mov ax, word ptr [bp + 6]
0x1ceb0:0cf4 a3fe38         mov word ptr [0x38fe], ax
0x1ceb0:0cf7 ff7608         push word ptr [bp + 8]
0x1ceb0:0cfa ff7606         push word ptr [bp + 6]
0x1ceb0:0cfd 0e             push cs
0x1ceb0:0cfe e8030c         call 0x1904
0x1ceb0:0d01 89ec           mov sp, bp
0x1ceb0:0d03 5d             pop bp
0x1ceb0:0d04 ca0400         retf 4
0x1ceb0:0d07 55             push bp ; FUNC
0x1ceb0:0d08 89e5           mov bp, sp
0x1ceb0:0d0a 83ec08         sub sp, 8
0x1ceb0:0d0d c47e08         les di, ptr [bp + 8]
0x1ceb0:0d10 06             push es
0x1ceb0:0d11 57             push di
0x1ceb0:0d12 8d7ef8         lea di, [bp - 8]
0x1ceb0:0d15 16             push ss
0x1ceb0:0d16 57             push di
0x1ceb0:0d17 b80800         mov ax, 8
0x1ceb0:0d1a 50             push ax
0x1ceb0:0d1b 9a5d02b430     lcall 0x30b4, 0x25d
0x1ceb0:0d20 0e             push cs
0x1ceb0:0d21 e8cf0a         call 0x17f3
0x1ceb0:0d24 3b4606         cmp ax, word ptr [bp + 6]
0x1ceb0:0d27 7308           jae 0xd31
0x1ceb0:0d29 c706b238f5ff   mov word ptr [0x38b2], 0xfff5
0x1ceb0:0d2f eb2b           jmp 0xd5c
0x1ceb0:0d31 c706fc380c00   mov word ptr [0x38fc], 0xc
0x1ceb0:0d37 8b4606         mov ax, word ptr [bp + 6]
0x1ceb0:0d3a a3fe38         mov word ptr [0x38fe], ax
0x1ceb0:0d3d 8d7ef8         lea di, [bp - 8]
0x1ceb0:0d40 16             push ss
0x1ceb0:0d41 57             push di
0x1ceb0:0d42 bf0039         mov di, 0x3900
0x1ceb0:0d45 1e             push ds
0x1ceb0:0d46 57             push di
0x1ceb0:0d47 b80800         mov ax, 8
0x1ceb0:0d4a 50             push ax
0x1ceb0:0d4b 9a5d02b430     lcall 0x30b4, 0x25d
0x1ceb0:0d50 8d7ef8         lea di, [bp - 8]
0x1ceb0:0d53 16             push ss
0x1ceb0:0d54 57             push di
0x1ceb0:0d55 ff7606         push word ptr [bp + 6]
0x1ceb0:0d58 0e             push cs
0x1ceb0:0d59 e8bf07         call 0x151b
0x1ceb0:0d5c 89ec           mov sp, bp
0x1ceb0:0d5e 5d             pop bp
0x1ceb0:0d5f ca0600         retf 6
0x1ceb0:0d62 55             push bp ; FUNC
0x1ceb0:0d63 89e5           mov bp, sp
0x1ceb0:0d65 83ec02         sub sp, 2
0x1ceb0:0d68 a1e638         mov ax, word ptr [0x38e6]
0x1ceb0:0d6b 31d2           xor dx, dx
0x1ceb0:0d6d 52             push dx
0x1ceb0:0d6e 50             push ax
0x1ceb0:0d6f a1e438         mov ax, word ptr [0x38e4]
0x1ceb0:0d72 31d2           xor dx, dx
0x1ceb0:0d74 8bc8           mov cx, ax
0x1ceb0:0d76 8bda           mov bx, dx
0x1ceb0:0d78 8b4604         mov ax, word ptr [bp + 4]
0x1ceb0:0d7b 31d2           xor dx, dx
0x1ceb0:0d7d 9a7902b430     lcall 0x30b4, 0x279
0x1ceb0:0d82 59             pop cx
0x1ceb0:0d83 5b             pop bx
0x1ceb0:0d84 9a9402b430     lcall 0x30b4, 0x294
0x1ceb0:0d89 8946fe         mov word ptr [bp - 2], ax
0x1ceb0:0d8c 8b46fe         mov ax, word ptr [bp - 2]
0x1ceb0:0d8f 89ec           mov sp, bp
0x1ceb0:0d91 5d             pop bp
0x1ceb0:0d92 c20200         ret 2
0x1ceb0:0d95 55             push bp ; FUNC
0x1ceb0:0d96 89e5           mov bp, sp
0x1ceb0:0d98 ff760e         push word ptr [bp + 0xe]
0x1ceb0:0d9b ff760c         push word ptr [bp + 0xc]
0x1ceb0:0d9e ff760a         push word ptr [bp + 0xa]
0x1ceb0:0da1 ff7608         push word ptr [bp + 8]
0x1ceb0:0da4 ff7606         push word ptr [bp + 6]
0x1ceb0:0da7 ff7606         push word ptr [bp + 6]
0x1ceb0:0daa e8b5ff         call 0xd62
0x1ceb0:0dad 50             push ax
0x1ceb0:0dae 0e             push cs
0x1ceb0:0daf e8e209         call 0x1794
0x1ceb0:0db2 89ec           mov sp, bp
0x1ceb0:0db4 5d             pop bp
0x1ceb0:0db5 ca0a00         retf 0xa
0x1ceb0:0db8 55             push bp ; FUNC
0x1ceb0:0db9 89e5           mov bp, sp
0x1ceb0:0dbb 837e060f       cmp word ptr [bp + 6], 0xf
0x1ceb0:0dbf 7602           jbe 0xdc3
0x1ceb0:0dc1 eb26           jmp 0xde9
0x1ceb0:0dc3 8a4606         mov al, byte ptr [bp + 6]
0x1ceb0:0dc6 a2da38         mov byte ptr [0x38da], al
0x1ceb0:0dc9 837e0600       cmp word ptr [bp + 6], 0
0x1ceb0:0dcd 7507           jne 0xdd6
0x1ceb0:0dcf c606153900     mov byte ptr [0x3915], 0
0x1ceb0:0dd4 eb0a           jmp 0xde0
0x1ceb0:0dd6 8b7e06         mov di, word ptr [bp + 6]
0x1ceb0:0dd9 8a851539       mov al, byte ptr [di + 0x3915]
0x1ceb0:0ddd a21539         mov byte ptr [0x3915], al
0x1ceb0:0de0 a01539         mov al, byte ptr [0x3915]
0x1ceb0:0de3 98             cwde 
0x1ceb0:0de4 50             push ax
0x1ceb0:0de5 0e             push cs
0x1ceb0:0de6 e8640a         call 0x184d
0x1ceb0:0de9 89ec           mov sp, bp
0x1ceb0:0deb 5d             pop bp
0x1ceb0:0dec ca0200         retf 2
0x1ceb0:0def 55             push bp ; FUNC
0x1ceb0:0df0 89e5           mov bp, sp
0x1ceb0:0df2 83ec1c         sub sp, 0x1c
0x1ceb0:0df5 803ee83800     cmp byte ptr [0x38e8], 0
0x1ceb0:0dfa 7503           jne 0xdff
0x1ceb0:0dfc e99200         jmp 0xe91
0x1ceb0:0dff c47e06         les di, ptr [bp + 6]
0x1ceb0:0e02 897ee6         mov word ptr [bp - 0x1a], di
0x1ceb0:0e05 8c46e8         mov word ptr [bp - 0x18], es
0x1ceb0:0e08 c47ee6         les di, ptr [bp - 0x1a]
0x1ceb0:0e0b 26803d10       cmp byte ptr es:[di], 0x10
0x1ceb0:0e0f 7606           jbe 0xe17
0x1ceb0:0e11 c646fd10       mov byte ptr [bp - 3], 0x10
0x1ceb0:0e15 eb09           jmp 0xe20
0x1ceb0:0e17 c47ee6         les di, ptr [bp - 0x1a]
0x1ceb0:0e1a 268a05         mov al, byte ptr es:[di]
0x1ceb0:0e1d 8846fd         mov byte ptr [bp - 3], al
0x1ceb0:0e20 8a46fd         mov al, byte ptr [bp - 3]
0x1ceb0:0e23 30e4           xor ah, ah
0x1ceb0:0e25 48             dec ax
0x1ceb0:0e26 8946e4         mov word ptr [bp - 0x1c], ax
0x1ceb0:0e29 31c0           xor ax, ax
0x1ceb0:0e2b 3b46e4         cmp ax, word ptr [bp - 0x1c]
0x1ceb0:0e2e 7f32           jg 0xe62
0x1ceb0:0e30 8946fe         mov word ptr [bp - 2], ax
0x1ceb0:0e33 eb03           jmp 0xe38
0x1ceb0:0e35 ff46fe         inc word ptr [bp - 2]
0x1ceb0:0e38 8b46fe         mov ax, word ptr [bp - 2]
0x1ceb0:0e3b c47ee6         les di, ptr [bp - 0x1a]
0x1ceb0:0e3e 03f8           add di, ax
0x1ceb0:0e40 26807d01ff     cmp byte ptr es:[di + 1], 0xff
0x1ceb0:0e45 7e13           jle 0xe5a
0x1ceb0:0e47 8b46fe         mov ax, word ptr [bp - 2]
0x1ceb0:0e4a c47ee6         les di, ptr [bp - 0x1a]
0x1ceb0:0e4d 03f8           add di, ax
0x1ceb0:0e4f 268a4501       mov al, byte ptr es:[di + 1]
0x1ceb0:0e53 8b7efe         mov di, word ptr [bp - 2]
0x1ceb0:0e56 88851539       mov byte ptr [di + 0x3915], al
0x1ceb0:0e5a 8b46fe         mov ax, word ptr [bp - 2]
0x1ceb0:0e5d 3b46e4         cmp ax, word ptr [bp - 0x1c]
0x1ceb0:0e60 75d3           jne 0xe35
0x1ceb0:0e62 c47ee6         les di, ptr [bp - 0x1a]
0x1ceb0:0e65 26807d01ff     cmp byte ptr es:[di + 1], 0xff
0x1ceb0:0e6a 7405           je 0xe71
0x1ceb0:0e6c c606da3800     mov byte ptr [0x38da], 0
0x1ceb0:0e71 bf1439         mov di, 0x3914
0x1ceb0:0e74 1e             push ds
0x1ceb0:0e75 57             push di
0x1ceb0:0e76 8d7eea         lea di, [bp - 0x16]
0x1ceb0:0e79 16             push ss
0x1ceb0:0e7a 57             push di
0x1ceb0:0e7b b81100         mov ax, 0x11
0x1ceb0:0e7e 50             push ax
0x1ceb0:0e7f 9af717b430     lcall 0x30b4, 0x17f7
0x1ceb0:0e84 c646fb00       mov byte ptr [bp - 5], 0
0x1ceb0:0e88 8d7eea         lea di, [bp - 0x16]
0x1ceb0:0e8b 16             push ss
0x1ceb0:0e8c 57             push di
0x1ceb0:0e8d 0e             push cs
0x1ceb0:0e8e e8050a         call 0x1896
0x1ceb0:0e91 89ec           mov sp, bp
0x1ceb0:0e93 5d             pop bp
0x1ceb0:0e94 ca0400         retf 4
0x1ceb0:0e97 55             push bp ; FUNC
0x1ceb0:0e98 89e5           mov bp, sp
0x1ceb0:0e9a 0e             push cs
0x1ceb0:0e9b e87509         call 0x1813
0x1ceb0:0e9e 89c7           mov di, ax
0x1ceb0:0ea0 8ec2           mov es, dx
0x1ceb0:0ea2 06             push es
0x1ceb0:0ea3 57             push di
0x1ceb0:0ea4 c47e06         les di, ptr [bp + 6]
0x1ceb0:0ea7 06             push es
0x1ceb0:0ea8 57             push di
0x1ceb0:0ea9 b81100         mov ax, 0x11
0x1ceb0:0eac 50             push ax
0x1ceb0:0ead 9a5d02b430     lcall 0x30b4, 0x25d
0x1ceb0:0eb2 89ec           mov sp, bp
0x1ceb0:0eb4 5d             pop bp
0x1ceb0:0eb5 ca0400         retf 4
0x1ceb0:0eb8 55             push bp ; FUNC
0x1ceb0:0eb9 89e5           mov bp, sp
0x1ceb0:0ebb 83ec04         sub sp, 4
0x1ceb0:0ebe ff760c         push word ptr [bp + 0xc]
0x1ceb0:0ec1 ff760a         push word ptr [bp + 0xa]
0x1ceb0:0ec4 ff7608         push word ptr [bp + 8]
0x1ceb0:0ec7 ff7606         push word ptr [bp + 6]
0x1ceb0:0eca 0e             push cs
0x1ceb0:0ecb e88b06         call 0x1559
0x1ceb0:0ece 8946fc         mov word ptr [bp - 4], ax
0x1ceb0:0ed1 837efcff       cmp word ptr [bp - 4], -1
0x1ceb0:0ed5 7506           jne 0xedd
0x1ceb0:0ed7 c706b238f5ff   mov word ptr [0x38b2], 0xfff5
0x1ceb0:0edd 8b46fc         mov ax, word ptr [bp - 4]
0x1ceb0:0ee0 8946fe         mov word ptr [bp - 2], ax
0x1ceb0:0ee3 8b46fe         mov ax, word ptr [bp - 2]
0x1ceb0:0ee6 89ec           mov sp, bp
0x1ceb0:0ee8 5d             pop bp
0x1ceb0:0ee9 ca0800         retf 8
0x1ceb0:0eec 55             push bp ; FUNC
0x1ceb0:0eed 89e5           mov bp, sp
0x1ceb0:0eef 83ec02         sub sp, 2
0x1ceb0:0ef2 c47e08         les di, ptr [bp + 8]
0x1ceb0:0ef5 268b4502       mov ax, word ptr es:[di + 2]
0x1ceb0:0ef9 8946fe         mov word ptr [bp - 2], ax
0x1ceb0:0efc 8b460c         mov ax, word ptr [bp + 0xc]
0x1ceb0:0eff 0306ee38       add ax, word ptr [0x38ee]
0x1ceb0:0f03 99             cdq 
0x1ceb0:0f04 8bc8           mov cx, ax
0x1ceb0:0f06 8bda           mov bx, dx
0x1ceb0:0f08 a15e38         mov ax, word ptr [0x385e]
0x1ceb0:0f0b 31d2           xor dx, dx
0x1ceb0:0f0d 2bc1           sub ax, cx
0x1ceb0:0f0f 1bd3           sbb dx, bx
0x1ceb0:0f11 c47e08         les di, ptr [bp + 8]
0x1ceb0:0f14 26894502       mov word ptr es:[di + 2], ax
0x1ceb0:0f18 c47e08         les di, ptr [bp + 8]
0x1ceb0:0f1b 268b4502       mov ax, word ptr es:[di + 2]
0x1ceb0:0f1f 3b46fe         cmp ax, word ptr [bp - 2]
0x1ceb0:0f22 760a           jbe 0xf2e
0x1ceb0:0f24 8b46fe         mov ax, word ptr [bp - 2]
0x1ceb0:0f27 c47e08         les di, ptr [bp + 8]
0x1ceb0:0f2a 26894502       mov word ptr es:[di + 2], ax
0x1ceb0:0f2e c47e08         les di, ptr [bp + 8]
0x1ceb0:0f31 268b05         mov ax, word ptr es:[di]
0x1ceb0:0f34 31d2           xor dx, dx
0x1ceb0:0f36 8bc8           mov cx, ax
0x1ceb0:0f38 8bda           mov bx, dx
0x1ceb0:0f3a 8b460e         mov ax, word ptr [bp + 0xe]
0x1ceb0:0f3d 0306ec38       add ax, word ptr [0x38ec]
0x1ceb0:0f41 99             cdq 
0x1ceb0:0f42 03c1           add ax, cx
0x1ceb0:0f44 13d3           adc dx, bx
0x1ceb0:0f46 8bc8           mov cx, ax
0x1ceb0:0f48 8bda           mov bx, dx
0x1ceb0:0f4a a15c38         mov ax, word ptr [0x385c]
0x1ceb0:0f4d 31d2           xor dx, dx
0x1ceb0:0f4f 3bd3           cmp dx, bx
0x1ceb0:0f51 7c26           jl 0xf79
0x1ceb0:0f53 7f04           jg 0xf59
0x1ceb0:0f55 3bc1           cmp ax, cx
0x1ceb0:0f57 7220           jb 0xf79
0x1ceb0:0f59 8b460e         mov ax, word ptr [bp + 0xe]
0x1ceb0:0f5c 0306ec38       add ax, word ptr [0x38ec]
0x1ceb0:0f60 09c0           or ax, ax
0x1ceb0:0f62 7c15           jl 0xf79
0x1ceb0:0f64 c47e08         les di, ptr [bp + 8]
0x1ceb0:0f67 26837d0200     cmp word ptr es:[di + 2], 0
0x1ceb0:0f6c 720b           jb 0xf79
0x1ceb0:0f6e 8b460c         mov ax, word ptr [bp + 0xc]
0x1ceb0:0f71 0306ee38       add ax, word ptr [0x38ee]
0x1ceb0:0f75 09c0           or ax, ax
0x1ceb0:0f77 7d0c           jge 0xf85
0x1ceb0:0f79 8b46fe         mov ax, word ptr [bp - 2]
0x1ceb0:0f7c c47e08         les di, ptr [bp + 8]
0x1ceb0:0f7f 26894502       mov word ptr es:[di + 2], ax
0x1ceb0:0f83 eb1c           jmp 0xfa1
0x1ceb0:0f85 ff760e         push word ptr [bp + 0xe]
0x1ceb0:0f88 ff760c         push word ptr [bp + 0xc]
0x1ceb0:0f8b c47e08         les di, ptr [bp + 8]
0x1ceb0:0f8e 06             push es
0x1ceb0:0f8f 57             push di
0x1ceb0:0f90 ff7606         push word ptr [bp + 6]
0x1ceb0:0f93 0e             push cs
0x1ceb0:0f94 e8b10a         call 0x1a48
0x1ceb0:0f97 8b46fe         mov ax, word ptr [bp - 2]
0x1ceb0:0f9a c47e08         les di, ptr [bp + 8]
0x1ceb0:0f9d 26894502       mov word ptr es:[di + 2], ax
0x1ceb0:0fa1 89ec           mov sp, bp
0x1ceb0:0fa3 5d             pop bp
0x1ceb0:0fa4 ca0a00         retf 0xa
0x1ceb0:0fa7 55             push bp ; FUNC
0x1ceb0:0fa8 89e5           mov bp, sp
0x1ceb0:0faa 837e0800       cmp word ptr [bp + 8], 0
0x1ceb0:0fae 7212           jb 0xfc2
0x1ceb0:0fb0 837e0802       cmp word ptr [bp + 8], 2
0x1ceb0:0fb4 770c           ja 0xfc2
0x1ceb0:0fb6 837e0600       cmp word ptr [bp + 6], 0
0x1ceb0:0fba 7206           jb 0xfc2
0x1ceb0:0fbc 837e0602       cmp word ptr [bp + 6], 2
0x1ceb0:0fc0 7608           jbe 0xfca
0x1ceb0:0fc2 c706b238f5ff   mov word ptr [0x38b2], 0xfff5
0x1ceb0:0fc8 eb16           jmp 0xfe0
0x1ceb0:0fca 8b4608         mov ax, word ptr [bp + 8]
0x1ceb0:0fcd a32c39         mov word ptr [0x392c], ax
0x1ceb0:0fd0 8b4606         mov ax, word ptr [bp + 6]
0x1ceb0:0fd3 a32e39         mov word ptr [0x392e], ax
0x1ceb0:0fd6 ff7608         push word ptr [bp + 8]
0x1ceb0:0fd9 ff7606         push word ptr [bp + 6]
0x1ceb0:0fdc 0e             push cs
0x1ceb0:0fdd e86505         call 0x1545
0x1ceb0:0fe0 89ec           mov sp, bp
0x1ceb0:0fe2 5d             pop bp
0x1ceb0:0fe3 ca0400         retf 4
0x1ceb0:0feb 55             push bp ; FUNC
0x1ceb0:0fec 89e5           mov bp, sp
0x1ceb0:0fee 81ec0a01       sub sp, 0x10a
0x1ceb0:0ff2 837e0a14       cmp word ptr [bp + 0xa], 0x14
0x1ceb0:0ff6 771d           ja 0x1015
0x1ceb0:0ff8 837e0a00       cmp word ptr [bp + 0xa], 0
0x1ceb0:0ffc 7217           jb 0x1015
0x1ceb0:0ffe 837e0a00       cmp word ptr [bp + 0xa], 0
0x1ceb0:1002 7424           je 0x1028
0x1ceb0:1004 8b460a         mov ax, word ptr [bp + 0xa]
0x1ceb0:1007 ba0f00         mov dx, 0xf
0x1ceb0:100a f7e2           mul dx
0x1ceb0:100c 8bf8           mov di, ax
0x1ceb0:100e 80bd931200     cmp byte ptr [di + 0x1293], 0
0x1ceb0:1013 7513           jne 0x1028
0x1ceb0:1015 c706b238f2ff   mov word ptr [0x38b2], 0xfff2
0x1ceb0:101b 31c0           xor ax, ax
0x1ceb0:101d 89460a         mov word ptr [bp + 0xa], ax
0x1ceb0:1020 c746060100     mov word ptr [bp + 6], 1
0x1ceb0:1025 e9ed01         jmp 0x1215
0x1ceb0:1028 837e0a00       cmp word ptr [bp + 0xa], 0
0x1ceb0:102c 7503           jne 0x1031
0x1ceb0:102e e9e401         jmp 0x1215
0x1ceb0:1031 8b460a         mov ax, word ptr [bp + 0xa]
0x1ceb0:1034 3b062639       cmp ax, word ptr [0x3926]
0x1ceb0:1038 7503           jne 0x103d
0x1ceb0:103a e9d801         jmp 0x1215
0x1ceb0:103d 8b460a         mov ax, word ptr [bp + 0xa]
0x1ceb0:1040 3b06e437       cmp ax, word ptr [0x37e4]
0x1ceb0:1044 7503           jne 0x1049
0x1ceb0:1046 e9b501         jmp 0x11fe
0x1ceb0:1049 833ee43700     cmp word ptr [0x37e4], 0
0x1ceb0:104e 7450           je 0x10a0
0x1ceb0:1050 a1e437         mov ax, word ptr [0x37e4]
0x1ceb0:1053 ba0f00         mov dx, 0xf
0x1ceb0:1056 f7e2           mul dx
0x1ceb0:1058 8bf8           mov di, ax
0x1ceb0:105a 81c78912       add di, 0x1289
0x1ceb0:105e 897ef6         mov word ptr [bp - 0xa], di
0x1ceb0:1061 8c5ef8         mov word ptr [bp - 8], ds
0x1ceb0:1064 c47ef6         les di, ptr [bp - 0xa]
0x1ceb0:1067 26837d0800     cmp word ptr es:[di + 8], 0
0x1ceb0:106c 7432           je 0x10a0
0x1ceb0:106e c47ef6         les di, ptr [bp - 0xa]
0x1ceb0:1071 06             push es
0x1ceb0:1072 57             push di
0x1ceb0:1073 c47ef6         les di, ptr [bp - 0xa]
0x1ceb0:1076 26ff7508       push word ptr es:[di + 8]
0x1ceb0:107a ff1e6037       lcall [0x3760]
0x1ceb0:107e c47ef6         les di, ptr [bp - 0xa]
0x1ceb0:1081 31c0           xor ax, ax
0x1ceb0:1083 268905         mov word ptr es:[di], ax
0x1ceb0:1086 26894502       mov word ptr es:[di + 2], ax
0x1ceb0:108a c47ef6         les di, ptr [bp - 0xa]
0x1ceb0:108d 31c0           xor ax, ax
0x1ceb0:108f 26894504       mov word ptr es:[di + 4], ax
0x1ceb0:1093 26894506       mov word ptr es:[di + 6], ax
0x1ceb0:1097 c47ef6         les di, ptr [bp - 0xa]
0x1ceb0:109a 31c0           xor ax, ax
0x1ceb0:109c 26894508       mov word ptr es:[di + 8], ax
0x1ceb0:10a0 8b460a         mov ax, word ptr [bp + 0xa]
0x1ceb0:10a3 ba0f00         mov dx, 0xf
0x1ceb0:10a6 f7e2           mul dx
0x1ceb0:10a8 8bf8           mov di, ax
0x1ceb0:10aa 81c78912       add di, 0x1289
0x1ceb0:10ae 897ef6         mov word ptr [bp - 0xa], di
0x1ceb0:10b1 8c5ef8         mov word ptr [bp - 8], ds
0x1ceb0:10b4 c47ef6         les di, ptr [bp - 0xa]
0x1ceb0:10b7 268b4504       mov ax, word ptr es:[di + 4]
0x1ceb0:10bb 260b4506       or ax, word ptr es:[di + 6]
0x1ceb0:10bf 7403           je 0x10c4
0x1ceb0:10c1 e93401         jmp 0x11f8
0x1ceb0:10c4 8dbef6fe       lea di, [bp - 0x10a]
0x1ceb0:10c8 16             push ss
0x1ceb0:10c9 57             push di
0x1ceb0:10ca c47ef6         les di, ptr [bp - 0xa]
0x1ceb0:10cd 81c70a00       add di, 0xa
0x1ceb0:10d1 06             push es
0x1ceb0:10d2 57             push di
0x1ceb0:10d3 9a3406b430     lcall 0x30b4, 0x634
0x1ceb0:10d8 bfe60f         mov di, 0xfe6 ; CSSTR[0x1de96]='.CHR'
0x1ceb0:10db 0e             push cs
0x1ceb0:10dc 57             push di
0x1ceb0:10dd 9ac106b430     lcall 0x30b4, 0x6c1
0x1ceb0:10e2 bfe637         mov di, 0x37e6
0x1ceb0:10e5 1e             push ds
0x1ceb0:10e6 57             push di
0x1ceb0:10e7 b80800         mov ax, 8
0x1ceb0:10ea 50             push ax
0x1ceb0:10eb 9a4e06b430     lcall 0x30b4, 0x64e
0x1ceb0:10f0 bffe37         mov di, 0x37fe
0x1ceb0:10f3 1e             push ds
0x1ceb0:10f4 57             push di
0x1ceb0:10f5 bfe637         mov di, 0x37e6
0x1ceb0:10f8 1e             push ds
0x1ceb0:10f9 57             push di
0x1ceb0:10fa 8d7efe         lea di, [bp - 2]
0x1ceb0:10fd 16             push ss
0x1ceb0:10fe 57             push di
0x1ceb0:10ff b8f3ff         mov ax, 0xfff3
0x1ceb0:1102 50             push ax
0x1ceb0:1103 e869f3         call 0x46f
0x1ceb0:1106 08c0           or al, al
0x1ceb0:1108 751a           jne 0x1124
0x1ceb0:110a 833eb238fd     cmp word ptr [0x38b2], -3
0x1ceb0:110f 7506           jne 0x1117
0x1ceb0:1111 c706b238f8ff   mov word ptr [0x38b2], 0xfff8
0x1ceb0:1117 31c0           xor ax, ax
0x1ceb0:1119 89460a         mov word ptr [bp + 0xa], ax
0x1ceb0:111c c746060100     mov word ptr [bp + 6], 1
0x1ceb0:1121 e9f100         jmp 0x1215
0x1ceb0:1124 c406e613       les ax, ptr [0x13e6]
0x1ceb0:1128 8cc2           mov dx, es
0x1ceb0:112a a35638         mov word ptr [0x3856], ax
0x1ceb0:112d 89165838       mov word ptr [0x3858], dx
0x1ceb0:1131 b8bd00         mov ax, 0xbd
0x1ceb0:1134 bafb2c         mov dx, 0x2cfb
0x1ceb0:1137 a3e613         mov word ptr [0x13e6], ax
0x1ceb0:113a 8916e813       mov word ptr [0x13e8], dx
0x1ceb0:113e 8d7efa         lea di, [bp - 6]
0x1ceb0:1141 16             push ss
0x1ceb0:1142 57             push di
0x1ceb0:1143 ff76fe         push word ptr [bp - 2]
0x1ceb0:1146 ff1e5c37       lcall [0x375c]
0x1ceb0:114a c4065638       les ax, ptr [0x3856]
0x1ceb0:114e 8cc2           mov dx, es
0x1ceb0:1150 a3e613         mov word ptr [0x13e6], ax
0x1ceb0:1153 8916e813       mov word ptr [0x13e8], dx
0x1ceb0:1157 8b46fa         mov ax, word ptr [bp - 6]
0x1ceb0:115a 0b46fc         or ax, word ptr [bp - 4]
0x1ceb0:115d 751d           jne 0x117c
0x1ceb0:115f bf6437         mov di, 0x3764
0x1ceb0:1162 1e             push ds
0x1ceb0:1163 57             push di
0x1ceb0:1164 9a6916b430     lcall 0x30b4, 0x1669
0x1ceb0:1169 c706b238f7ff   mov word ptr [0x38b2], 0xfff7
0x1ceb0:116f 31c0           xor ax, ax
0x1ceb0:1171 89460a         mov word ptr [bp + 0xa], ax
0x1ceb0:1174 c746060100     mov word ptr [bp + 6], 1
0x1ceb0:1179 e99900         jmp 0x1215
0x1ceb0:117c bf6437         mov di, 0x3764
0x1ceb0:117f 1e             push ds
0x1ceb0:1180 57             push di
0x1ceb0:1181 c47efa         les di, ptr [bp - 6]
0x1ceb0:1184 06             push es
0x1ceb0:1185 57             push di
0x1ceb0:1186 ff76fe         push word ptr [bp - 2]
0x1ceb0:1189 31c0           xor ax, ax
0x1ceb0:118b 50             push ax
0x1ceb0:118c 50             push ax
0x1ceb0:118d 9ad316b430     lcall 0x30b4, 0x16d3
0x1ceb0:1192 bf6437         mov di, 0x3764
0x1ceb0:1195 1e             push ds
0x1ceb0:1196 57             push di
0x1ceb0:1197 9a6916b430     lcall 0x30b4, 0x1669
0x1ceb0:119c 9a0702b430     lcall 0x30b4, 0x207
0x1ceb0:11a1 09c0           or ax, ax
0x1ceb0:11a3 751c           jne 0x11c1
0x1ceb0:11a5 ff76fc         push word ptr [bp - 4]
0x1ceb0:11a8 ff76fa         push word ptr [bp - 6]
0x1ceb0:11ab 0e             push cs
0x1ceb0:11ac e8caf0         call 0x279
0x1ceb0:11af 99             cdq 
0x1ceb0:11b0 8bc8           mov cx, ax
0x1ceb0:11b2 8bda           mov bx, dx
0x1ceb0:11b4 8b460a         mov ax, word ptr [bp + 0xa]
0x1ceb0:11b7 31d2           xor dx, dx
0x1ceb0:11b9 3bd3           cmp dx, bx
0x1ceb0:11bb 7504           jne 0x11c1
0x1ceb0:11bd 3bc1           cmp ax, cx
0x1ceb0:11bf 741e           je 0x11df
0x1ceb0:11c1 c706b238f3ff   mov word ptr [0x38b2], 0xfff3
0x1ceb0:11c7 8d7efa         lea di, [bp - 6]
0x1ceb0:11ca 16             push ss
0x1ceb0:11cb 57             push di
0x1ceb0:11cc ff76fe         push word ptr [bp - 2]
0x1ceb0:11cf ff1e6037       lcall [0x3760]
0x1ceb0:11d3 31c0           xor ax, ax
0x1ceb0:11d5 89460a         mov word ptr [bp + 0xa], ax
0x1ceb0:11d8 c746060100     mov word ptr [bp + 6], 1
0x1ceb0:11dd eb36           jmp 0x1215
0x1ceb0:11df 8b46fe         mov ax, word ptr [bp - 2]
0x1ceb0:11e2 c47ef6         les di, ptr [bp - 0xa]
0x1ceb0:11e5 26894508       mov word ptr es:[di + 8], ax
0x1ceb0:11e9 c446fa         les ax, ptr [bp - 6]
0x1ceb0:11ec 8cc2           mov dx, es
0x1ceb0:11ee c47ef6         les di, ptr [bp - 0xa]
0x1ceb0:11f1 268905         mov word ptr es:[di], ax
0x1ceb0:11f4 26895502       mov word ptr es:[di + 2], dx
0x1ceb0:11f8 8b460a         mov ax, word ptr [bp + 0xa]
0x1ceb0:11fb a3e437         mov word ptr [0x37e4], ax
0x1ceb0:11fe 8b460a         mov ax, word ptr [bp + 0xa]
0x1ceb0:1201 ba0f00         mov dx, 0xf
0x1ceb0:1204 f7e2           mul dx
0x1ceb0:1206 8bf8           mov di, ax
0x1ceb0:1208 c4858d12       les ax, ptr [di + 0x128d]
0x1ceb0:120c 8cc2           mov dx, es
0x1ceb0:120e a3d038         mov word ptr [0x38d0], ax
0x1ceb0:1211 8916d238       mov word ptr [0x38d2], dx
0x1ceb0:1215 8b460a         mov ax, word ptr [bp + 0xa]
0x1ceb0:1218 a32639         mov word ptr [0x3926], ax
0x1ceb0:121b 8b4608         mov ax, word ptr [bp + 8]
0x1ceb0:121e a32839         mov word ptr [0x3928], ax
0x1ceb0:1221 8b4606         mov ax, word ptr [bp + 6]
0x1ceb0:1224 a32a39         mov word ptr [0x392a], ax
0x1ceb0:1227 ff760a         push word ptr [bp + 0xa]
0x1ceb0:122a ff7608         push word ptr [bp + 8]
0x1ceb0:122d ff7606         push word ptr [bp + 6]
0x1ceb0:1230 0e             push cs
0x1ceb0:1231 e81b07         call 0x194f
0x1ceb0:1234 89ec           mov sp, bp
0x1ceb0:1236 5d             pop bp
0x1ceb0:1237 ca0600         retf 6
0x1ceb0:123a 55             push bp ; FUNC
0x1ceb0:123b 89e5           mov bp, sp
0x1ceb0:123d 81ec0801       sub sp, 0x108
0x1ceb0:1241 c47e0a         les di, ptr [bp + 0xa]
0x1ceb0:1244 06             push es
0x1ceb0:1245 57             push di
0x1ceb0:1246 8dbefefe       lea di, [bp - 0x102]
0x1ceb0:124a 16             push ss
0x1ceb0:124b 57             push di
0x1ceb0:124c b8ff00         mov ax, 0xff
0x1ceb0:124f 50             push ax
0x1ceb0:1250 9a4e06b430     lcall 0x30b4, 0x64e
0x1ceb0:1255 8a86fefe       mov al, byte ptr [bp - 0x102]
0x1ceb0:1259 30e4           xor ah, ah
0x1ceb0:125b 8986fafe       mov word ptr [bp - 0x106], ax
0x1ceb0:125f b80100         mov ax, 1
0x1ceb0:1262 3b86fafe       cmp ax, word ptr [bp - 0x106]
0x1ceb0:1266 7f2a           jg 0x1292
0x1ceb0:1268 8986fcfe       mov word ptr [bp - 0x104], ax
0x1ceb0:126c eb04           jmp 0x1272
0x1ceb0:126e ff86fcfe       inc word ptr [bp - 0x104]
0x1ceb0:1272 8bbefcfe       mov di, word ptr [bp - 0x104]
0x1ceb0:1276 8a83fefe       mov al, byte ptr [bp + di - 0x102]
0x1ceb0:127a 50             push ax
0x1ceb0:127b 9ab618b430     lcall 0x30b4, 0x18b6
0x1ceb0:1280 8bbefcfe       mov di, word ptr [bp - 0x104]
0x1ceb0:1284 8883fefe       mov byte ptr [bp + di - 0x102], al
0x1ceb0:1288 8b86fcfe       mov ax, word ptr [bp - 0x104]
0x1ceb0:128c 3b86fafe       cmp ax, word ptr [bp - 0x106]
0x1ceb0:1290 75dc           jne 0x126e
0x1ceb0:1292 a15238         mov ax, word ptr [0x3852]
0x1ceb0:1295 8986fafe       mov word ptr [bp - 0x106], ax
0x1ceb0:1299 31c0           xor ax, ax
0x1ceb0:129b 3b86fafe       cmp ax, word ptr [bp - 0x106]
0x1ceb0:129f 7f53           jg 0x12f4
0x1ceb0:12a1 8986fcfe       mov word ptr [bp - 0x104], ax
0x1ceb0:12a5 eb04           jmp 0x12ab
0x1ceb0:12a7 ff86fcfe       inc word ptr [bp - 0x104]
0x1ceb0:12ab 8b86fcfe       mov ax, word ptr [bp - 0x104]
0x1ceb0:12af ba1a00         mov dx, 0x1a
0x1ceb0:12b2 f7e2           mul dx
0x1ceb0:12b4 8bf8           mov di, ax
0x1ceb0:12b6 81c77a11       add di, 0x117a
0x1ceb0:12ba 1e             push ds
0x1ceb0:12bb 57             push di
0x1ceb0:12bc 8dbefefe       lea di, [bp - 0x102]
0x1ceb0:12c0 16             push ss
0x1ceb0:12c1 57             push di
0x1ceb0:12c2 9a2407b430     lcall 0x30b4, 0x724
0x1ceb0:12c7 7521           jne 0x12ea
0x1ceb0:12c9 8b86fcfe       mov ax, word ptr [bp - 0x104]
0x1ceb0:12cd 8946fe         mov word ptr [bp - 2], ax
0x1ceb0:12d0 c44e06         les cx, ptr [bp + 6]
0x1ceb0:12d3 8cc3           mov bx, es
0x1ceb0:12d5 8b86fcfe       mov ax, word ptr [bp - 0x104]
0x1ceb0:12d9 ba1a00         mov dx, 0x1a
0x1ceb0:12dc f7e2           mul dx
0x1ceb0:12de 8bf8           mov di, ax
0x1ceb0:12e0 898d8c11       mov word ptr [di + 0x118c], cx
0x1ceb0:12e4 899d8e11       mov word ptr [di + 0x118e], bx
0x1ceb0:12e8 eb64           jmp 0x134e
0x1ceb0:12ea 8b86fcfe       mov ax, word ptr [bp - 0x104]
0x1ceb0:12ee 3b86fafe       cmp ax, word ptr [bp - 0x106]
0x1ceb0:12f2 75b3           jne 0x12a7
0x1ceb0:12f4 833e52380a     cmp word ptr [0x3852], 0xa
0x1ceb0:12f9 7c0d           jl 0x1308
0x1ceb0:12fb c746fef5ff     mov word ptr [bp - 2], 0xfff5
0x1ceb0:1300 c706b238f5ff   mov word ptr [0x38b2], 0xfff5
0x1ceb0:1306 eb46           jmp 0x134e
0x1ceb0:1308 a15238         mov ax, word ptr [0x3852]
0x1ceb0:130b ba1a00         mov dx, 0x1a
0x1ceb0:130e f7e2           mul dx
0x1ceb0:1310 8bf8           mov di, ax
0x1ceb0:1312 81c77a11       add di, 0x117a
0x1ceb0:1316 89bef8fe       mov word ptr [bp - 0x108], di
0x1ceb0:131a 8c9efafe       mov word ptr [bp - 0x106], ds
0x1ceb0:131e 8dbefefe       lea di, [bp - 0x102]
0x1ceb0:1322 16             push ss
0x1ceb0:1323 57             push di
0x1ceb0:1324 c4bef8fe       les di, ptr [bp - 0x108]
0x1ceb0:1328 06             push es
0x1ceb0:1329 57             push di
0x1ceb0:132a b80800         mov ax, 8
0x1ceb0:132d 50             push ax
0x1ceb0:132e 9a4e06b430     lcall 0x30b4, 0x64e
0x1ceb0:1333 c44606         les ax, ptr [bp + 6]
0x1ceb0:1336 8cc2           mov dx, es
0x1ceb0:1338 c4bef8fe       les di, ptr [bp - 0x108]
0x1ceb0:133c 26894512       mov word ptr es:[di + 0x12], ax
0x1ceb0:1340 26895514       mov word ptr es:[di + 0x14], dx
0x1ceb0:1344 a15238         mov ax, word ptr [0x3852]
0x1ceb0:1347 8946fe         mov word ptr [bp - 2], ax
0x1ceb0:134a ff065238       inc word ptr [0x3852]
0x1ceb0:134e 8b46fe         mov ax, word ptr [bp - 2]
0x1ceb0:1351 89ec           mov sp, bp
0x1ceb0:1353 5d             pop bp
0x1ceb0:1354 ca0800         retf 8
0x1ceb0:1357 55             push bp ; FUNC
0x1ceb0:1358 89e5           mov bp, sp
0x1ceb0:135a 31c0           xor ax, ax
0x1ceb0:135c a3b238         mov word ptr [0x38b2], ax
0x1ceb0:135f c706e4130001   mov word ptr [0x13e4], 0x100
0x1ceb0:1365 c70650380010   mov word ptr [0x3850], 0x1000
0x1ceb0:136b 0e             push cs
0x1ceb0:136c e8c002         call 0x162f
0x1ceb0:136f e887f0         call 0x3f9
0x1ceb0:1372 b8d100         mov ax, 0xd1
0x1ceb0:1375 bafb2c         mov dx, 0x2cfb
0x1ceb0:1378 a35c37         mov word ptr [0x375c], ax
0x1ceb0:137b 89165e37       mov word ptr [0x375e], dx
0x1ceb0:137f b8e700         mov ax, 0xe7
0x1ceb0:1382 bafb2c         mov dx, 0x2cfb
0x1ceb0:1385 a36037         mov word ptr [0x3760], ax
0x1ceb0:1388 89166237       mov word ptr [0x3762], dx
0x1ceb0:138c c606e63700     mov byte ptr [0x37e6], 0
0x1ceb0:1391 c606f03700     mov byte ptr [0x37f0], 0
0x1ceb0:1396 c70652380600   mov word ptr [0x3852], 6
0x1ceb0:139c c70654380a00   mov word ptr [0x3854], 0xa
0x1ceb0:13a2 c706ea380100   mov word ptr [0x38ea], 1
0x1ceb0:13a8 c706e4380100   mov word ptr [0x38e4], 1
0x1ceb0:13ae c706e6380100   mov word ptr [0x38e6], 1
0x1ceb0:13b4 89ec           mov sp, bp
0x1ceb0:13b6 5d             pop bp
0x1ceb0:13b7 cb             retf 
0x1ceb0:13b8 06             push es ; FUNC
0x1ceb0:13b9 53             push bx
0x1ceb0:13ba cb             retf 
0x1ceb0:13bb 803e3d39ff     cmp byte ptr [0x393d], 0xff ; FUNC
0x1ceb0:13c0 7537           jne 0x13f9
0x1ceb0:13c2 803eea38a5     cmp byte ptr [0x38ea], 0xa5
0x1ceb0:13c7 7506           jne 0x13cf
0x1ceb0:13c9 c6063d3900     mov byte ptr [0x393d], 0
0x1ceb0:13ce c3             ret 
0x1ceb0:13cf b40f           mov ah, 0xf
0x1ceb0:13d1 cd10           int 0x10
0x1ceb0:13d3 a23d39         mov byte ptr [0x393d], al
0x1ceb0:13d6 b84000         mov ax, 0x40
0x1ceb0:13d9 8ec0           mov es, ax
0x1ceb0:13db bb1000         mov bx, 0x10
0x1ceb0:13de 268a07         mov al, byte ptr es:[bx]
0x1ceb0:13e1 a23e39         mov byte ptr [0x393e], al
0x1ceb0:13e4 803e363905     cmp byte ptr [0x3936], 5
0x1ceb0:13e9 740e           je 0x13f9
0x1ceb0:13eb 803e363907     cmp byte ptr [0x3936], 7
0x1ceb0:13f0 7407           je 0x13f9
0x1ceb0:13f2 24cf           and al, 0xcf
0x1ceb0:13f4 0c20           or al, 0x20
0x1ceb0:13f6 268807         mov byte ptr es:[bx], al
0x1ceb0:13f9 c3             ret 
0x1ceb0:1406 c6063d39ff     mov byte ptr [0x393d], 0xff ; FUNC
0x1ceb0:140b 55             push bp
0x1ceb0:140c 8bec           mov bp, sp
0x1ceb0:140e 33c0           xor ax, ax
0x1ceb0:1410 8a2e3739       mov ch, byte ptr [0x3937]
0x1ceb0:1414 803e363905     cmp byte ptr [0x3936], 5
0x1ceb0:1419 7502           jne 0x141d
0x1ceb0:141b b503           mov ch, 3
0x1ceb0:141d 8a0e3539       mov cl, byte ptr [0x3935]
0x1ceb0:1421 c45e06         les bx, ptr [bp + 6]
0x1ceb0:1424 b401           mov ah, 1
0x1ceb0:1426 26807f1600     cmp byte ptr es:[bx + 0x16], 0
0x1ceb0:142b 7506           jne 0x1433
0x1ceb0:142d 32e4           xor ah, ah
0x1ceb0:142f c41ecc38       les bx, ptr [0x38cc]
0x1ceb0:1433 be0000         mov si, 0
0x1ceb0:1436 ff1eba38       lcall [0x38ba]
0x1ceb0:143a 891ed438       mov word ptr [0x38d4], bx
0x1ceb0:143e 8c06d638       mov word ptr [0x38d6], es
0x1ceb0:1442 5d             pop bp
0x1ceb0:1443 ca0400         retf 4
0x1ceb0:1446 55             push bp ; FUNC
0x1ceb0:1447 8bec           mov bp, sp
0x1ceb0:1449 8b460e         mov ax, word ptr [bp + 0xe]
0x1ceb0:144c 8b5e0c         mov bx, word ptr [bp + 0xc]
0x1ceb0:144f 8b4e0a         mov cx, word ptr [bp + 0xa]
0x1ceb0:1452 8b5608         mov dx, word ptr [bp + 8]
0x1ceb0:1455 807e0600       cmp byte ptr [bp + 6], 0
0x1ceb0:1459 7503           jne 0x145e
0x1ceb0:145b 80cc80         or ah, 0x80
0x1ceb0:145e be3800         mov si, 0x38
0x1ceb0:1461 ff1eba38       lcall [0x38ba]
0x1ceb0:1465 5d             pop bp
0x1ceb0:1466 ca0a00         retf 0xa
0x1ceb0:1495 55             push bp ; FUNC
0x1ceb0:1496 8bec           mov bp, sp
0x1ceb0:1498 803e3d39ff     cmp byte ptr [0x393d], 0xff
0x1ceb0:149d 7423           je 0x14c2
0x1ceb0:149f be0600         mov si, 6
0x1ceb0:14a2 ff1eba38       lcall [0x38ba]
0x1ceb0:14a6 803eea38a5     cmp byte ptr [0x38ea], 0xa5
0x1ceb0:14ab 7415           je 0x14c2
0x1ceb0:14ad b84000         mov ax, 0x40
0x1ceb0:14b0 8ec0           mov es, ax
0x1ceb0:14b2 bb1000         mov bx, 0x10
0x1ceb0:14b5 a03e39         mov al, byte ptr [0x393e]
0x1ceb0:14b8 268807         mov byte ptr es:[bx], al
0x1ceb0:14bb 32e4           xor ah, ah
0x1ceb0:14bd a03d39         mov al, byte ptr [0x393d]
0x1ceb0:14c0 cd10           int 0x10
0x1ceb0:14c2 c6063d39ff     mov byte ptr [0x393d], 0xff
0x1ceb0:14c7 5d             pop bp
0x1ceb0:14c8 cb             retf 
0x1ceb0:14f7 58             pop ax
0x1ceb0:14f8 9ab813fb2c     lcall 0x2cfb, 0x13b8
0x1ceb0:14fd 5d             pop bp
0x1ceb0:14fe ca0200         retf 2
0x1ceb0:1501 55             push bp ; FUNC
0x1ceb0:1502 8bec           mov bp, sp
0x1ceb0:1504 8a4606         mov al, byte ptr [bp + 6]
0x1ceb0:1507 32e4           xor ah, ah
0x1ceb0:1509 50             push ax
0x1ceb0:150a be3200         mov si, 0x32
0x1ceb0:150d ff1eba38       lcall [0x38ba]
0x1ceb0:1511 268b5f0e       mov bx, word ptr es:[bx + 0xe]
0x1ceb0:1515 ebe0           jmp 0x14f7
0x1ceb0:151b 55             push bp ; FUNC
0x1ceb0:151c 8bec           mov bp, sp
0x1ceb0:151e 8a6606         mov ah, byte ptr [bp + 6]
0x1ceb0:1521 8826d938       mov byte ptr [0x38d9], ah
0x1ceb0:1525 a0d838         mov al, byte ptr [0x38d8]
0x1ceb0:1528 be1e00         mov si, 0x1e
0x1ceb0:152b ff1eba38       lcall [0x38ba]
0x1ceb0:152f c606dc380c     mov byte ptr [0x38dc], 0xc
0x1ceb0:1534 c45e08         les bx, ptr [bp + 8]
0x1ceb0:1537 b8ffff         mov ax, 0xffff
0x1ceb0:153a be2000         mov si, 0x20
0x1ceb0:153d ff1eba38       lcall [0x38ba]
0x1ceb0:1541 5d             pop bp
0x1ceb0:1542 ca0600         retf 6
0x1ceb0:1545 55             push bp ; FUNC
0x1ceb0:1546 8bec           mov bp, sp
0x1ceb0:1548 8a6608         mov ah, byte ptr [bp + 8]
0x1ceb0:154b 8a4606         mov al, byte ptr [bp + 6]
0x1ceb0:154e be2a00         mov si, 0x2a
0x1ceb0:1551 ff1eba38       lcall [0x38ba]
0x1ceb0:1555 5d             pop bp
0x1ceb0:1556 ca0400         retf 4
0x1ceb0:1559 55             push bp ; FUNC
0x1ceb0:155a 8bec           mov bp, sp
0x1ceb0:155c 8b4608         mov ax, word ptr [bp + 8]
0x1ceb0:155f 2b460c         sub ax, word ptr [bp + 0xc]
0x1ceb0:1562 7902           jns 0x1566
0x1ceb0:1564 f7d8           neg ax
0x1ceb0:1566 40             inc ax
0x1ceb0:1567 050700         add ax, 7
0x1ceb0:156a d1e8           shr ax, 1
0x1ceb0:156c d1e8           shr ax, 1
0x1ceb0:156e d1e8           shr ax, 1
0x1ceb0:1570 50             push ax
0x1ceb0:1571 be3200         mov si, 0x32
0x1ceb0:1574 ff1eba38       lcall [0x38ba]
0x1ceb0:1578 268b5f08       mov bx, word ptr es:[bx + 8]
0x1ceb0:157c 9ab813fb2c     lcall 0x2cfb, 0x13b8
0x1ceb0:1581 5b             pop bx
0x1ceb0:1582 f7e3           mul bx
0x1ceb0:1584 8b4e06         mov cx, word ptr [bp + 6]
0x1ceb0:1587 2b4e0a         sub cx, word ptr [bp + 0xa]
0x1ceb0:158a 7902           jns 0x158e
0x1ceb0:158c f7d9           neg cx
0x1ceb0:158e 41             inc cx
0x1ceb0:158f f7e1           mul cx
0x1ceb0:1591 050600         add ax, 6
0x1ceb0:1594 7204           jb 0x159a
0x1ceb0:1596 23d2           and dx, dx
0x1ceb0:1598 7405           je 0x159f
0x1ceb0:159a b8ffff         mov ax, 0xffff
0x1ceb0:159d 8bd0           mov dx, ax
0x1ceb0:159f 5d             pop bp
0x1ceb0:15a0 ca0800         retf 8
0x1ceb0:15a3 55             push bp ; FUNC
0x1ceb0:15a4 8bec           mov bp, sp
0x1ceb0:15a6 c6063439ff     mov byte ptr [0x3934], 0xff
0x1ceb0:15ab c606353900     mov byte ptr [0x3935], 0
0x1ceb0:15b0 c60637390a     mov byte ptr [0x3937], 0xa
0x1ceb0:15b5 c47e0a         les di, ptr [bp + 0xa]
0x1ceb0:15b8 268a05         mov al, byte ptr es:[di]
0x1ceb0:15bb a23639         mov byte ptr [0x3936], al
0x1ceb0:15be 22c0           and al, al
0x1ceb0:15c0 7508           jne 0x15ca
0x1ceb0:15c2 e84800         call 0x160d
0x1ceb0:15c5 a03439         mov al, byte ptr [0x3934]
0x1ceb0:15c8 eb25           jmp 0x15ef
0x1ceb0:15ca c47e06         les di, ptr [bp + 6]
0x1ceb0:15cd 268a05         mov al, byte ptr es:[di]
0x1ceb0:15d0 a23539         mov byte ptr [0x3935], al
0x1ceb0:15d3 c47e0a         les di, ptr [bp + 0xa]
0x1ceb0:15d6 268a1d         mov bl, byte ptr es:[di]
0x1ceb0:15d9 22db           and bl, bl
0x1ceb0:15db 781a           js 0x15f7
0x1ceb0:15dd 32ff           xor bh, bh
0x1ceb0:15df 2e8a877e1a     mov al, byte ptr cs:[bx + 0x1a7e]
0x1ceb0:15e4 a23739         mov byte ptr [0x3937], al
0x1ceb0:15e7 2e8a87621a     mov al, byte ptr cs:[bx + 0x1a62]
0x1ceb0:15ec a23439         mov byte ptr [0x3934], al
0x1ceb0:15ef c47e0e         les di, ptr [bp + 0xe]
0x1ceb0:15f2 32e4           xor ah, ah
0x1ceb0:15f4 268905         mov word ptr es:[di], ax
0x1ceb0:15f7 5d             pop bp
0x1ceb0:15f8 ca0c00         retf 0xc
0x1ceb0:15fb 55             push bp ; FUNC
0x1ceb0:15fc 8bec           mov bp, sp
0x1ceb0:15fe ff363439       push word ptr [0x3934]
0x1ceb0:1602 e80800         call 0x160d
0x1ceb0:1605 8f063439       pop word ptr [0x3934]
0x1ceb0:1609 5d             pop bp
0x1ceb0:160a ca0800         retf 8
0x1ceb0:160d 55             push bp ; FUNC
0x1ceb0:160e e87b04         call 0x1a8c
0x1ceb0:1611 5d             pop bp
0x1ceb0:1612 c47e0a         les di, ptr [bp + 0xa]
0x1ceb0:1615 a03639         mov al, byte ptr [0x3936]
0x1ceb0:1618 32e4           xor ah, ah
0x1ceb0:161a 3cff           cmp al, 0xff
0x1ceb0:161c 7502           jne 0x1620
0x1ceb0:161e 8ae0           mov ah, al
0x1ceb0:1620 268905         mov word ptr es:[di], ax
0x1ceb0:1623 32e4           xor ah, ah
0x1ceb0:1625 a03539         mov al, byte ptr [0x3935]
0x1ceb0:1628 c47e06         les di, ptr [bp + 6]
0x1ceb0:162b 268905         mov word ptr es:[di], ax
0x1ceb0:162e c3             ret 
0x1ceb0:162f 33c0           xor ax, ax ; FUNC
0x1ceb0:1631 c6063439ff     mov byte ptr [0x3934], 0xff
0x1ceb0:1636 a23539         mov byte ptr [0x3935], al
0x1ceb0:1639 a23639         mov byte ptr [0x3936], al
0x1ceb0:163c a23739         mov byte ptr [0x3937], al
0x1ceb0:163f a23839         mov byte ptr [0x3938], al
0x1ceb0:1642 a33939         mov word ptr [0x3939], ax
0x1ceb0:1645 a33b39         mov word ptr [0x393b], ax
0x1ceb0:1648 c6063d39ff     mov byte ptr [0x393d], 0xff
0x1ceb0:164d a23e39         mov byte ptr [0x393e], al
0x1ceb0:1650 cb             retf 
0x1ceb0:1651 55             push bp ; FUNC
0x1ceb0:1652 8bec           mov bp, sp
0x1ceb0:1654 e864fd         call 0x13bb
0x1ceb0:1657 c45e06         les bx, ptr [bp + 6]
0x1ceb0:165a 891e3939       mov word ptr [0x3939], bx
0x1ceb0:165e 8c063b39       mov word ptr [0x393b], es
0x1ceb0:1662 be0200         mov si, 2
0x1ceb0:1665 ff1eba38       lcall [0x38ba]
0x1ceb0:1669 5d             pop bp
0x1ceb0:166a ca0400         retf 4
0x1ceb0:166d 55             push bp ; FUNC
0x1ceb0:166e 8bec           mov bp, sp
0x1ceb0:1670 be0400         mov si, 4
0x1ceb0:1673 ff1eba38       lcall [0x38ba]
0x1ceb0:1677 5d             pop bp
0x1ceb0:1678 cb             retf 
0x1ceb0:1679 55             push bp ; FUNC
0x1ceb0:167a 8bec           mov bp, sp
0x1ceb0:167c 8b4608         mov ax, word ptr [bp + 8]
0x1ceb0:167f 8b5e06         mov bx, word ptr [bp + 6]
0x1ceb0:1682 be0800         mov si, 8
0x1ceb0:1685 ff1eba38       lcall [0x38ba]
0x1ceb0:1689 5d             pop bp
0x1ceb0:168a ca0400         retf 4
0x1ceb0:16a1 55             push bp ; FUNC
0x1ceb0:16a2 8bec           mov bp, sp
0x1ceb0:16a4 8b460c         mov ax, word ptr [bp + 0xc]
0x1ceb0:16a7 8b5e0a         mov bx, word ptr [bp + 0xa]
0x1ceb0:16aa 8b4e08         mov cx, word ptr [bp + 8]
0x1ceb0:16ad 8b5606         mov dx, word ptr [bp + 6]
0x1ceb0:16b0 be0c00         mov si, 0xc
0x1ceb0:16b3 ff1eba38       lcall [0x38ba]
0x1ceb0:16b7 5d             pop bp
0x1ceb0:16b8 ca0800         retf 8
0x1ceb0:16d2 55             push bp ; FUNC
0x1ceb0:16d3 8bec           mov bp, sp
0x1ceb0:16d5 8b4e0a         mov cx, word ptr [bp + 0xa]
0x1ceb0:16d8 c45e06         les bx, ptr [bp + 6]
0x1ceb0:16db b80700         mov ax, 7
0x1ceb0:16de be0e00         mov si, 0xe
0x1ceb0:16e1 ff1eba38       lcall [0x38ba]
0x1ceb0:16e5 5d             pop bp
0x1ceb0:16e6 ca0600         retf 6
0x1ceb0:16e9 55             push bp ; FUNC
0x1ceb0:16ea 8bec           mov bp, sp
0x1ceb0:16ec 8b460c         mov ax, word ptr [bp + 0xc]
0x1ceb0:16ef 8b5e0a         mov bx, word ptr [bp + 0xa]
0x1ceb0:16f2 8b4e08         mov cx, word ptr [bp + 8]
0x1ceb0:16f5 8b5606         mov dx, word ptr [bp + 6]
0x1ceb0:16f8 be1200         mov si, 0x12
0x1ceb0:16fb ff1eba38       lcall [0x38ba]
0x1ceb0:16ff 5d             pop bp
0x1ceb0:1700 ca0800         retf 8
0x1ceb0:1794 55             push bp ; FUNC
0x1ceb0:1795 8bec           mov bp, sp
0x1ceb0:1797 8b4610         mov ax, word ptr [bp + 0x10]
0x1ceb0:179a 8b5e0e         mov bx, word ptr [bp + 0xe]
0x1ceb0:179d be0800         mov si, 8
0x1ceb0:17a0 ff1eba38       lcall [0x38ba]
0x1ceb0:17a4 8b460c         mov ax, word ptr [bp + 0xc]
0x1ceb0:17a7 8b5e0a         mov bx, word ptr [bp + 0xa]
0x1ceb0:17aa 8b4e08         mov cx, word ptr [bp + 8]
0x1ceb0:17ad 8b5606         mov dx, word ptr [bp + 6]
0x1ceb0:17b0 be1600         mov si, 0x16
0x1ceb0:17b3 ff1eba38       lcall [0x38ba]
0x1ceb0:17b7 5d             pop bp
0x1ceb0:17b8 ca0c00         retf 0xc
0x1ceb0:17db 55             push bp ; FUNC
0x1ceb0:17dc 8bec           mov bp, sp
0x1ceb0:17de 8a4606         mov al, byte ptr [bp + 6]
0x1ceb0:17e1 a2d838         mov byte ptr [0x38d8], al
0x1ceb0:17e4 8a26d938       mov ah, byte ptr [0x38d9]
0x1ceb0:17e8 be1e00         mov si, 0x1e
0x1ceb0:17eb ff1eba38       lcall [0x38ba]
0x1ceb0:17ef 5d             pop bp
0x1ceb0:17f0 ca0200         retf 2
0x1ceb0:17f3 55             push bp ; FUNC
0x1ceb0:17f4 8bec           mov bp, sp
0x1ceb0:17f6 32c0           xor al, al
0x1ceb0:17f8 be3a00         mov si, 0x3a
0x1ceb0:17fb ff1eba38       lcall [0x38ba]
0x1ceb0:17ff 8bc1           mov ax, cx
0x1ceb0:1801 5d             pop bp
0x1ceb0:1802 cb             retf 
0x1ceb0:1803 55             push bp ; FUNC
0x1ceb0:1804 8bec           mov bp, sp
0x1ceb0:1806 32c0           xor al, al
0x1ceb0:1808 be3a00         mov si, 0x3a
0x1ceb0:180b ff1eba38       lcall [0x38ba]
0x1ceb0:180f 8bc3           mov ax, bx
0x1ceb0:1811 5d             pop bp
0x1ceb0:1812 cb             retf 
0x1ceb0:1813 55             push bp ; FUNC
0x1ceb0:1814 8bec           mov bp, sp
0x1ceb0:1816 b001           mov al, 1
0x1ceb0:1818 be3a00         mov si, 0x3a
0x1ceb0:181b ff1eba38       lcall [0x38ba]
0x1ceb0:181f 8cc2           mov dx, es
0x1ceb0:1821 8bc3           mov ax, bx
0x1ceb0:1823 5d             pop bp
0x1ceb0:1824 cb             retf 
0x1ceb0:183c 55             push bp ; FUNC
0x1ceb0:183d 8bec           mov bp, sp
0x1ceb0:183f b001           mov al, 1
0x1ceb0:1841 be0000         mov si, 0
0x1ceb0:1844 ff1eba38       lcall [0x38ba]
0x1ceb0:1848 8bc1           mov ax, cx
0x1ceb0:184a 48             dec ax
0x1ceb0:184b 5d             pop bp
0x1ceb0:184c cb             retf 
0x1ceb0:184d 55             push bp ; FUNC
0x1ceb0:184e 8bec           mov bp, sp
0x1ceb0:1850 8a5e06         mov bl, byte ptr [bp + 6]
0x1ceb0:1853 32ff           xor bh, bh
0x1ceb0:1855 b8ffff         mov ax, 0xffff
0x1ceb0:1858 be1a00         mov si, 0x1a
0x1ceb0:185b ff1eba38       lcall [0x38ba]
0x1ceb0:185f 5d             pop bp
0x1ceb0:1860 ca0200         retf 2
0x1ceb0:1863 55             push bp ; FUNC
0x1ceb0:1864 8bec           mov bp, sp
0x1ceb0:1866 8b460c         mov ax, word ptr [bp + 0xc]
0x1ceb0:1869 80cc80         or ah, 0x80
0x1ceb0:186c 8b5e0a         mov bx, word ptr [bp + 0xa]
0x1ceb0:186f 8b4e08         mov cx, word ptr [bp + 8]
0x1ceb0:1872 8b5606         mov dx, word ptr [bp + 6]
0x1ceb0:1875 be1a00         mov si, 0x1a
0x1ceb0:1878 ff1eba38       lcall [0x38ba]
0x1ceb0:187c 5d             pop bp
0x1ceb0:187d ca0800         retf 8
0x1ceb0:1896 55             push bp ; FUNC
0x1ceb0:1897 8bec           mov bp, sp
0x1ceb0:1899 c45e06         les bx, ptr [bp + 6]
0x1ceb0:189c 43             inc bx
0x1ceb0:189d be1c00         mov si, 0x1c
0x1ceb0:18a0 ff1eba38       lcall [0x38ba]
0x1ceb0:18a4 5d             pop bp
0x1ceb0:18a5 ca0400         retf 4
0x1ceb0:18a8 55             push bp ; FUNC
0x1ceb0:18a9 8bec           mov bp, sp
0x1ceb0:18ab 8b460a         mov ax, word ptr [bp + 0xa]
0x1ceb0:18ae a2db38         mov byte ptr [0x38db], al
0x1ceb0:18b1 8b5e08         mov bx, word ptr [bp + 8]
0x1ceb0:18b4 8a4e06         mov cl, byte ptr [bp + 6]
0x1ceb0:18b7 880e3839       mov byte ptr [0x3938], cl
0x1ceb0:18bb 32ed           xor ch, ch
0x1ceb0:18bd be2200         mov si, 0x22
0x1ceb0:18c0 ff1eba38       lcall [0x38ba]
0x1ceb0:18c4 5d             pop bp
0x1ceb0:18c5 ca0600         retf 6
0x1ceb0:1904 55             push bp ; FUNC
0x1ceb0:1905 8bec           mov bp, sp
0x1ceb0:1907 8a6606         mov ah, byte ptr [bp + 6]
0x1ceb0:190a 8826d938       mov byte ptr [0x38d9], ah
0x1ceb0:190e a0d838         mov al, byte ptr [0x38d8]
0x1ceb0:1911 be1e00         mov si, 0x1e
0x1ceb0:1914 ff1eba38       lcall [0x38ba]
0x1ceb0:1918 8a4608         mov al, byte ptr [bp + 8]
0x1ceb0:191b a2dc38         mov byte ptr [0x38dc], al
0x1ceb0:191e 8ae0           mov ah, al
0x1ceb0:1920 be2000         mov si, 0x20
0x1ceb0:1923 ff1eba38       lcall [0x38ba]
0x1ceb0:1927 5d             pop bp
0x1ceb0:1928 ca0400         retf 4
0x1ceb0:194f 55             push bp ; FUNC
0x1ceb0:1950 8bec           mov bp, sp
0x1ceb0:1952 c41ed438       les bx, ptr [0x38d4]
0x1ceb0:1956 268b5f10       mov bx, word ptr es:[bx + 0x10]
0x1ceb0:195a 81e37f7f       and bx, 0x7f7f
0x1ceb0:195e 8a5606         mov dl, byte ptr [bp + 6]
0x1ceb0:1961 8ac7           mov al, bh
0x1ceb0:1963 f6e2           mul dl
0x1ceb0:1965 8bc8           mov cx, ax
0x1ceb0:1967 8ac3           mov al, bl
0x1ceb0:1969 f6e2           mul dl
0x1ceb0:196b 8bd8           mov bx, ax
0x1ceb0:196d 8a460a         mov al, byte ptr [bp + 0xa]
0x1ceb0:1970 8a6608         mov ah, byte ptr [bp + 8]
0x1ceb0:1973 22c0           and al, al
0x1ceb0:1975 7415           je 0x198c
0x1ceb0:1977 c43ed438       les di, ptr [0x38d4]
0x1ceb0:197b 26807d0103     cmp byte ptr es:[di + 1], 3
0x1ceb0:1980 740a           je 0x198c
0x1ceb0:1982 8aca           mov cl, dl
0x1ceb0:1984 32ed           xor ch, ch
0x1ceb0:1986 8bd9           mov bx, cx
0x1ceb0:1988 8b16d238       mov dx, word ptr [0x38d2]
0x1ceb0:198c be2400         mov si, 0x24
0x1ceb0:198f ff1eba38       lcall [0x38ba]
0x1ceb0:1993 5d             pop bp
0x1ceb0:1994 ca0600         retf 6
0x1ceb0:19fd 55             push bp ; FUNC
0x1ceb0:19fe 8bec           mov bp, sp
0x1ceb0:1a00 8b460a         mov ax, word ptr [bp + 0xa]
0x1ceb0:1a03 8b5e08         mov bx, word ptr [bp + 8]
0x1ceb0:1a06 8a5606         mov dl, byte ptr [bp + 6]
0x1ceb0:1a09 be3000         mov si, 0x30
0x1ceb0:1a0c ff1eba38       lcall [0x38ba]
0x1ceb0:1a10 5d             pop bp
0x1ceb0:1a11 ca0600         retf 6
0x1ceb0:1a14 55             push bp ; FUNC
0x1ceb0:1a15 8bec           mov bp, sp
0x1ceb0:1a17 c45e06         les bx, ptr [bp + 6]
0x1ceb0:1a1a 8b4e10         mov cx, word ptr [bp + 0x10]
0x1ceb0:1a1d 8b560e         mov dx, word ptr [bp + 0xe]
0x1ceb0:1a20 8b760c         mov si, word ptr [bp + 0xc]
0x1ceb0:1a23 8b7e0a         mov di, word ptr [bp + 0xa]
0x1ceb0:1a26 3bce           cmp cx, si
0x1ceb0:1a28 7202           jb 0x1a2c
0x1ceb0:1a2a 87f1           xchg cx, si
0x1ceb0:1a2c 3bd7           cmp dx, di
0x1ceb0:1a2e 7202           jb 0x1a32
0x1ceb0:1a30 87fa           xchg dx, di
0x1ceb0:1a32 2bf1           sub si, cx
0x1ceb0:1a34 268937         mov word ptr es:[bx], si
0x1ceb0:1a37 2bfa           sub di, dx
0x1ceb0:1a39 26897f02       mov word ptr es:[bx + 2], di
0x1ceb0:1a3d be3400         mov si, 0x34
0x1ceb0:1a40 ff1eba38       lcall [0x38ba]
0x1ceb0:1a44 5d             pop bp
0x1ceb0:1a45 ca0c00         retf 0xc
0x1ceb0:1a48 55             push bp ; FUNC
0x1ceb0:1a49 8bec           mov bp, sp
0x1ceb0:1a4b c45e08         les bx, ptr [bp + 8]
0x1ceb0:1a4e 8b4e0e         mov cx, word ptr [bp + 0xe]
0x1ceb0:1a51 8b560c         mov dx, word ptr [bp + 0xc]
0x1ceb0:1a54 8a4606         mov al, byte ptr [bp + 6]
0x1ceb0:1a57 be3600         mov si, 0x36
0x1ceb0:1a5a ff1eba38       lcall [0x38ba]
0x1ceb0:1a5e 5d             pop bp
0x1ceb0:1a5f ca0a00         retf 0xa
0x1ceb0:1a8c c6063439ff     mov byte ptr [0x3934], 0xff ; FUNC
0x1ceb0:1a91 c6063639ff     mov byte ptr [0x3936], 0xff
0x1ceb0:1a96 c606353900     mov byte ptr [0x3935], 0
0x1ceb0:1a9b e82400         call 0x1ac2
0x1ceb0:1a9e 8a1e3639       mov bl, byte ptr [0x3936]
0x1ceb0:1aa2 80fbff         cmp bl, 0xff
0x1ceb0:1aa5 741a           je 0x1ac1
0x1ceb0:1aa7 32ff           xor bh, bh
0x1ceb0:1aa9 2e8a87621a     mov al, byte ptr cs:[bx + 0x1a62]
0x1ceb0:1aae a23439         mov byte ptr [0x3934], al
0x1ceb0:1ab1 2e8a87701a     mov al, byte ptr cs:[bx + 0x1a70]
0x1ceb0:1ab6 a23539         mov byte ptr [0x3935], al
0x1ceb0:1ab9 2e8a877e1a     mov al, byte ptr cs:[bx + 0x1a7e]
0x1ceb0:1abe a23739         mov byte ptr [0x3937], al
0x1ceb0:1ac1 c3             ret 
0x1ceb0:1ac2 b40f           mov ah, 0xf ; FUNC
0x1ceb0:1ac4 cd10           int 0x10
0x1ceb0:1ac6 3c07           cmp al, 7
0x1ceb0:1ac8 7431           je 0x1afb
0x1ceb0:1aca e8ea00         call 0x1bb7
0x1ceb0:1acd 7306           jae 0x1ad5
0x1ceb0:1acf c606363906     mov byte ptr [0x3936], 6
0x1ceb0:1ad4 c3             ret 
0x1ceb0:1ad5 e85100         call 0x1b29
0x1ceb0:1ad8 7304           jae 0x1ade
0x1ceb0:1ada e86a00         call 0x1b47
0x1ceb0:1add c3             ret 
0x1ceb0:1ade e80b01         call 0x1bec
0x1ceb0:1ae1 23c0           and ax, ax
0x1ceb0:1ae3 7406           je 0x1aeb
0x1ceb0:1ae5 c60636390a     mov byte ptr [0x3936], 0xa
0x1ceb0:1aea c3             ret 
0x1ceb0:1aeb c606363901     mov byte ptr [0x3936], 1
0x1ceb0:1af0 e8a300         call 0x1b96
0x1ceb0:1af3 7305           jae 0x1afa
0x1ceb0:1af5 c606363902     mov byte ptr [0x3936], 2
0x1ceb0:1afa c3             ret 
0x1ceb0:1afb e82b00         call 0x1b29
0x1ceb0:1afe 72da           jb 0x1ada
0x1ceb0:1b00 e8b700         call 0x1bba
0x1ceb0:1b03 22c0           and al, al
0x1ceb0:1b05 7406           je 0x1b0d
0x1ceb0:1b07 c606363907     mov byte ptr [0x3936], 7
0x1ceb0:1b0c c3             ret 
0x1ceb0:1b0d be00b8         mov si, 0xb800
0x1ceb0:1b10 8ec6           mov es, si
0x1ceb0:1b12 33f6           xor si, si
0x1ceb0:1b14 268b04         mov ax, word ptr es:[si]
0x1ceb0:1b17 f7d0           not ax
0x1ceb0:1b19 26f714         not word ptr es:[si]
0x1ceb0:1b1c 90             nop 
0x1ceb0:1b1d 90             nop 
0x1ceb0:1b1e 263b04         cmp ax, word ptr es:[si]
0x1ceb0:1b21 7505           jne 0x1b28
0x1ceb0:1b23 c606363901     mov byte ptr [0x3936], 1
0x1ceb0:1b28 c3             ret 
0x1ceb0:1b29 b80012         mov ax, 0x1200 ; FUNC
0x1ceb0:1b2c b310           mov bl, 0x10
0x1ceb0:1b2e b7ff           mov bh, 0xff
0x1ceb0:1b30 b10f           mov cl, 0xf
0x1ceb0:1b32 cd10           int 0x10
0x1ceb0:1b34 80f90c         cmp cl, 0xc
0x1ceb0:1b37 7d0c           jge 0x1b45
0x1ceb0:1b39 80ff01         cmp bh, 1
0x1ceb0:1b3c 7f07           jg 0x1b45
0x1ceb0:1b3e 80fb03         cmp bl, 3
0x1ceb0:1b41 7f02           jg 0x1b45
0x1ceb0:1b43 f9             stc 
0x1ceb0:1b44 c3             ret 
0x1ceb0:1b45 f8             clc 
0x1ceb0:1b46 c3             ret 
0x1ceb0:1b47 c606363904     mov byte ptr [0x3936], 4 ; FUNC
0x1ceb0:1b4c 80ff01         cmp bh, 1
0x1ceb0:1b4f 7430           je 0x1b81
0x1ceb0:1b51 e83300         call 0x1b87
0x1ceb0:1b54 722a           jb 0x1b80
0x1ceb0:1b56 22db           and bl, bl
0x1ceb0:1b58 7426           je 0x1b80
0x1ceb0:1b5a c606363903     mov byte ptr [0x3936], 3
0x1ceb0:1b5f e83400         call 0x1b96
0x1ceb0:1b62 7217           jb 0x1b7b
0x1ceb0:1b64 bb00c0         mov bx, 0xc000
0x1ceb0:1b67 8ec3           mov es, bx
0x1ceb0:1b69 bb3900         mov bx, 0x39
0x1ceb0:1b6c 26813f5a34     cmp word ptr es:[bx], 0x345a
0x1ceb0:1b71 750d           jne 0x1b80
0x1ceb0:1b73 26817f023439   cmp word ptr es:[bx + 2], 0x3934
0x1ceb0:1b79 7505           jne 0x1b80
0x1ceb0:1b7b c606363909     mov byte ptr [0x3936], 9
0x1ceb0:1b80 c3             ret 
0x1ceb0:1b81 c606363905     mov byte ptr [0x3936], 5
0x1ceb0:1b86 c3             ret 
0x1ceb0:1b87 80f902         cmp cl, 2 ; FUNC
0x1ceb0:1b8a 7209           jb 0x1b95
0x1ceb0:1b8c 80f906         cmp cl, 6
0x1ceb0:1b8f f5             cmc 
0x1ceb0:1b90 7303           jae 0x1b95
0x1ceb0:1b92 80f908         cmp cl, 8
0x1ceb0:1b95 c3             ret 
0x1ceb0:1b96 b8001a         mov ax, 0x1a00 ; FUNC
0x1ceb0:1b99 cd10           int 0x10
0x1ceb0:1b9b 3c1a           cmp al, 0x1a
0x1ceb0:1b9d 7516           jne 0x1bb5
0x1ceb0:1b9f 80fb07         cmp bl, 7
0x1ceb0:1ba2 740f           je 0x1bb3
0x1ceb0:1ba4 80fb08         cmp bl, 8
0x1ceb0:1ba7 740a           je 0x1bb3
0x1ceb0:1ba9 80fb0b         cmp bl, 0xb
0x1ceb0:1bac 7207           jb 0x1bb5
0x1ceb0:1bae 80fb0c         cmp bl, 0xc
0x1ceb0:1bb1 7702           ja 0x1bb5
0x1ceb0:1bb3 f9             stc 
0x1ceb0:1bb4 c3             ret 
0x1ceb0:1bb5 f8             clc 
0x1ceb0:1bb6 c3             ret 
0x1ceb0:1bb7 32c0           xor al, al ; FUNC
0x1ceb0:1bb9 c3             ret 
0x1ceb0:1bba baba03         mov dx, 0x3ba ; FUNC
0x1ceb0:1bbd 32db           xor bl, bl
0x1ceb0:1bbf ec             in al, dx
0x1ceb0:1bc0 2480           and al, 0x80
0x1ceb0:1bc2 8ae0           mov ah, al
0x1ceb0:1bc4 b90080         mov cx, 0x8000
0x1ceb0:1bc7 ec             in al, dx
0x1ceb0:1bc8 2480           and al, 0x80
0x1ceb0:1bca 3ac4           cmp al, ah
0x1ceb0:1bcc 7407           je 0x1bd5
0x1ceb0:1bce fec3           inc bl
0x1ceb0:1bd0 80fb0a         cmp bl, 0xa
0x1ceb0:1bd3 7305           jae 0x1bda
0x1ceb0:1bd5 e2f0           loop 0x1bc7
0x1ceb0:1bd7 32c0           xor al, al
0x1ceb0:1bd9 c3             ret 
0x1ceb0:1bda b90080         mov cx, 0x8000
0x1ceb0:1bdd ec             in al, dx
0x1ceb0:1bde 2430           and al, 0x30
0x1ceb0:1be0 3c10           cmp al, 0x10
0x1ceb0:1be2 7505           jne 0x1be9
0x1ceb0:1be4 e2f7           loop 0x1bdd
0x1ceb0:1be6 b002           mov al, 2
0x1ceb0:1be8 c3             ret 
0x1ceb0:1be9 b001           mov al, 1
0x1ceb0:1beb c3             ret 
0x1ceb0:1bec b006           mov al, 6 ; FUNC
0x1ceb0:1bee 33c9           xor cx, cx
0x1ceb0:1bf0 33d2           xor dx, dx
0x1ceb0:1bf2 b430           mov ah, 0x30
0x1ceb0:1bf4 cd10           int 0x10
0x1ceb0:1bf6 8bc1           mov ax, cx
0x1ceb0:1bf8 0bc2           or ax, dx
0x1ceb0:1bfa 741d           je 0x1c19
0x1ceb0:1bfc 1e             push ds
0x1ceb0:1bfd 8ed9           mov ds, cx
0x1ceb0:1bff 8bda           mov bx, dx
0x1ceb0:1c01 8a4702         mov al, byte ptr [bx + 2]
0x1ceb0:1c04 1f             pop ds
0x1ceb0:1c05 0ac0           or al, al
0x1ceb0:1c07 7404           je 0x1c0d
0x1ceb0:1c09 3c02           cmp al, 2
0x1ceb0:1c0b 750c           jne 0x1c19
0x1ceb0:1c0d ba8801         mov dx, 0x188
0x1ceb0:1c10 ec             in al, dx
0x1ceb0:1c11 a804           test al, 4
0x1ceb0:1c13 7404           je 0x1c19
0x1ceb0:1c15 b80100         mov ax, 1
0x1ceb0:1c18 c3             ret 
0x1ceb0:1c19 33c0           xor ax, ax
0x1ceb0:1c1b c3             ret 
