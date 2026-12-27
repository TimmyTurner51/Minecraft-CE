; Return (a*b+512)>>10 exactly, without long runtime helpers.
; abs(a) < 65536, abs(b) <= 1024. Compute floor(abs(ab)/256)
; in a 24-bit accumulator. Round half towards positive infinity.
assume adl=1
section .text
public _q10
_q10:
    ld iy,0
    add iy,sp
    ld de,(iy+3)
    ld a,(iy+5)
    xor a,(iy+8)
    push af
    bit 7,(iy+5)
    jr z,.aok
    ld hl,0
    or a,a
    sbc hl,de
    ex de,hl
.aok:
    ld bc,(iy+6)
    bit 7,(iy+8)
    jr z,.bok
    ld hl,0
    or a,a
    sbc hl,bc
    push hl
    pop bc
.bok:
    ld h,d
    ld l,b
    mlt hl
    ; upper product * 256 using a shifted stack load
    push hl
    ld h,e
    ld l,c
    mlt hl
    ld a,l
    ld (.tail+1),a
    ld a,h
    pop hl
    push bc
    ld b,d
    mlt bc
    ex (sp),hl
    ld d,h
    mlt de
    ld hl,0
    ld l,a
    add hl,bc
    add hl,de
    pop de
    ; add (de<<8) by shifting left twice per bit pair
    ex de,hl
    repeat 8
        add hl,hl
    end repeat
    add hl,de
    pop af
    jp m,.negative
    inc hl
    inc hl
    jr .divide
.negative:
    ; floor((-n+512)/1024) = -floor((n+511)/1024).
    inc hl
.tail:
    ld a,0
    or a,a
    jr z,.exact
    inc hl
.exact:
    call .divide
    ex de,hl
    or a,a
    sbc hl,hl
    sbc hl,de
    ret
.divide:
    repeat 6
        add hl,hl
    end repeat
    ld (.product),hl
    ld hl,(.product+1)
    ret
.product:
    dl 0
    db 0
