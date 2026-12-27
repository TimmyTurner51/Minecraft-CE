; Update only the first boundary distances and origin fractions during a walk.
; first = (delta*frac + 128) >> 8. Three partial products cover all 24 bits.
assume adl=1
section .text
public _refresh_axis
extern _launchT, _refreshLimit
extern _axisNegative, _axisOrigin, _fracByte
_refresh_axis:
    push ix
    ld de,(_launchT)
    ld hl,0
    or a,a
    sbc hl,de
    ld (.negT1+1),hl
    ld (.negT2+1),hl
    ld (.addT1+1),de
    ld (.addT2+1),de
    ld a,(_refreshLimit)
    ld (.range+1),a
    ld ix,(_axisOrigin)
    ld iy,(_axisNegative)
    ld bc,0
    ld de,0
.refresh:
    lea ix,ix+16
    lea iy,iy-16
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
    ld bc,(ix+3)
.negT1:
    ld de,0
    ld a,8
    add hl,de
    jr c,.posdone
.pos:
    inc a
    add hl,bc
    jr nc,.pos
.posdone:
.addT1:
    ld de,0
    add hl,de
    ld (ix+12),hl
    cp a,16
    jr c,.safe
    xor a,a
.safe:
    bit 2,(ix+10) ; face 2/3 is X, 4/5 is Z
    jr nz,.storepos
    rlca
    rlca
    rlca
    rlca
.storepos:
    ld (ix+15),a
    ld hl,(iy)
.negT2:
    ld de,0
    ld a,8
    add hl,de
    jr c,.negdone
.neg:
    dec a
    add hl,bc
    jr nc,.neg
.negdone:
.addT2:
    ld de,0
    add hl,de
    ld (iy+12),hl
    cp a,16
    jr c,.negok
    xor a,a
.negok:
    bit 2,(ix+10)
    jr nz,.storeneg
    rlca
    rlca
    rlca
    rlca
.storeneg:
    ld (iy+15),a
    ld bc,0
    ld de,0
    ld a,(ix+9)
.range:
    cp a,232 ; view-dependent magnitude bound
    jp nz,.refresh
    pop ix
    ret
