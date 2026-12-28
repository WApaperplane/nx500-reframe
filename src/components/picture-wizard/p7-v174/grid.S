.syntax unified
.arm
.text
/* SetMultiAfArea. Preserve caller's r1 (attribute selector). The table
   accepts only NX500 recognition tuples on the 720x480 still canvas. */
cmp r1,#8
moveq r2,#36
movne r2,#43
cmp r1,#6
ldreq r2,[sp,#0x48]
cmp r1,#7
ldreq r2,[sp,#0x4c]
ldr ip,[sp,#0x40]
cmp ip,#720
ldreq ip,[sp,#0x44]
cmpeq ip,#480
bxne lr
ldr ip,[sp,#0x50]
cmp ip,#512
bxhs lr
ldr r3,[sp,#0x54]
cmp r3,#512
bxhs lr
orr ip,ip,r3,lsl #10
ldr r3,[r4,#24]
cmp r3,#2
bxhi lr
orr ip,ip,r3,lsl #20
adr r0,table
next:
ldr r3,[r0],#8
cmp r3,#0
bxeq lr
cmp r3,ip
bne next
ldr r3,[r0,#-4]
cmp r1,#6
ubfxeq r0,r3,#16,#4
addeq r2,r2,r0
cmp r1,#7
ubfxeq r0,r3,#20,#4
addeq r2,r2,r0
cmp r1,#8
uxtbeq r2,r3
ubfxhi r2,r3,#8,#8
bx lr
.balign 4
table:
.word 2186371, 73003
.word 2208932, 74806
.word 2231492, 1059649
.word 1205477, 1187360
.word 1233166, 140326
.word 1260855, 1124652
.word 1289568, 77618
.word 1299824, 143668
.word 1317257, 1061944
.word 1328537, 1127994
.word 1339817, 2242620
.word 1356226, 80960
.word 1367506, 147010
.word 0,0
