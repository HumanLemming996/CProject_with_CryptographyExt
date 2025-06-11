ldr w0,#0x3f200000

ldr w1, #0x40
str w1, [w0]

ldr w2, #0x4

main:
    str w2, [w0, #0x1c]

    ldr w3, #0x2ffffff
    delay:
        subs w3, w3, #0x1
        cmp w3, #0x0
        b.ne delay

    str w2, [w0, #0x28]


    ldr w3, #0x2ffffff
        delay2:
            subs w3, w3, #0x1
            cmp w3, #0x0
            b.ne delay2

    b main