.syntax unified
.thumb
.text
.org 0x0
begin:
ldrh r0,[sp,#16]
subw r0,r0,#2020
lsls r0,#27
lsrs r0,#27
cmp r0,#10
blo numeric
adds r0,#7
numeric:
adds r0,#48
ldrh r2,[sp,#18]
cmp r2,#10
blo month
adds r2,#7
month:
adds r2,#48
addw r1,r5,#0x211
b.n decide
.org 0x28
days:
.org 0xce
decide:
cmp r3,#1
beq adobe
normal:
strb r0,[r1]
strb r2,[r1,#1]
b.n days
adobe:
cmp r7,#0
bne normal
movs r3,#95
strb r3,[r1]
strb r0,[r1,#1]
strb r2,[r1,#2]
ldrh r2,[sp,#20]
cmp r2,#10
blo day
adds r2,#7
day:
adds r2,#48
strb r2,[r1,#3]
movs r2,#0
strb r2,[r1,#4]
mov r7,r1
b.w next
.set next,begin-0x1a8
