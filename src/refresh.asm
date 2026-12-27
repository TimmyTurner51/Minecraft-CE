; Update only the first boundary distances and origin fractions during a walk.
; first = (delta*frac + 128) >> 8. Three partial products cover all 24 bits.
assume adl=1
section .text
public _refresh_axis
extern _axisOrigin, _fracByte
_refresh_axis:
    push ix
    ld ix,(_axisOrigin)
    lea iy,ix
    ld bc,0
    ld de,0
.refresh:
    lea ix,ix+12
    lea iy,iy-12
    ld a,(_fracByte)
    ld (ix+11),a
    ld (iy+11),a
    ld b,a
    ld c,(ix+3)
    mlt bc
    ld d,a
    ld e,(ix+4)
    mlt de
    ld a,c
    add a,128
    ld a,b
    adc a,0
    ld hl,0
    ld l,a
    add hl,de
    ld a,(ix+5)
    or a,a
    jr z,.noupper
    ld b,a
    ld c,(ix+11)
    mlt bc
    ld de,0
    ld d,c
    add hl,de
    ld a,b
    or a,a
    jr z,.noupper
    ld de,65536
.carry:
    add hl,de
    dec a
    jr nz,.carry
    ld de,0
.noupper:
    ld (iy),hl
    ex de,hl
    ld hl,(ix+3)
    or a,a
    sbc hl,de
    ld (ix),hl
    ld de,0
    ld a,(ix+9)
    cp a,232 ; MAX_DIR in render.c
    jr nz,.refresh
    pop ix
    ret
