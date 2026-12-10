.syntax unified
.cpu cortex-m4
.fpu fpv4-sp-d16
.thumb

.equ PIN_MUX_ADDR, 0xA000E000
.equ MSIO_CFG_BASE, 0xA000C500

.section .text
.global main

main:
    // config output pins ( and activate green led )
    ldr r0, MSIO_PAD_MUX_CTL
    ldr r1, =0x7777
    str r1, [r0]
    ldr r0, MSIO_PAD_CFG0
    ldr r1, =0x0DFF
    str r1, [r0]
    ldr r0, MSIO_PAD_CFG1
    ldr r1, =0xFF
    str r1, [r0]
    // wait a second
    ldr r0, =1000
    bl delay_ms
    // first flash the green one
    ldr r3, MASK_GREEN_LED
do_5_flashes:
    ldr r2, =5
flash:
    ldr r5, MSIO_PAD_CFG0
    ldr r4, [r5]
    orr r4, 0xFF00
    str r4, [r5]
    ldr r0, =1000
    bl delay_ms 
    and r4, r3
    str r4, [r5]
    ldr r0, =1000
    bl delay_ms
    subs r2,r2,1
    cmp r2,0
    bne flash
    beq change_color
    
change_color:
    ldr r2,MASK_GREEN_LED
    cmp r3,r2
    bne set_green
    beq set_red

set_green:
    ldr r3,MASK_GREEN_LED
    b do_5_flashes

set_red:
    ldr r3, MASK_RED_LED
    b do_5_flashes

delay_ms:
    cmp r0,0
    beq delay_done

delay_outer:
    ldr r1,=5000
delay_inner:
    subs r1,r1,1
    bne delay_inner
    subs r0,r0,1
    bne delay_outer
delay_done:
    bx lr

.end:
b end

.align 4

MSIO_PAD_MUX_CTL: .word PIN_MUX_ADDR + 0x294
MSIO_PAD_CFG0: .word MSIO_CFG_BASE + 0x3c
MSIO_PAD_CFG1: .word MSIO_CFG_BASE + 0x40
MASK_GREEN_LED: .word 0xFFFF0DFF
MASK_RED_LED: .word 0xFFFF0EFF
