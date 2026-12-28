.syntax unified
.arm
.text
/* setupMfWindowInfo, after mode reads. Keep r0 and r4-r10, including
   original frame format r7. Fallback replays displaced MOV. */
movw r3,#3
movt r3,#7
cmp r10,r3
bne stock
sub r1,r7,#0x450000
cmp r1,#4
bhi stock
movw r1,#0x4fc0
movt r1,#0x80b8
ldr r1,[r1]
lsr r2,r1,#20
movw r3,#0x572
cmp r2,r3
bne stock
ubfx r2,r1,#0,#10
ubfx r3,r1,#10,#10
/* Bounded grid indices. The exact OEM centre is (2340,1528).
   X step 32 from 164, Y step 48 from 88. */
cmp r2,#132
cmpls r3,#58
bhi stock
mov r5,#164
add r5,r5,r2,lsl #5
add r3,r3,r3,lsl #1
mov r4,#88
add r4,r4,r3,lsl #4
mov r7,r5
mov r8,r4
movw ip,#0x23b4
movt ip,#0x8015
bx ip
stock:
mov r3,#0x1d
movw ip,#0x21d8
movt ip,#0x8015
bx ip
