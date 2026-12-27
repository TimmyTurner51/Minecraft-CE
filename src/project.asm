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

; Produce the distant grid heights, lowest reachable voxel and exact
; vertical jump state for one scanline. yd is a signed direction.
public _project_heights
extern _xs
extern _eyeY, _levels, _limitT, _launchT, _ray, _afterY, _jumpY, _layerMask, _rowFloor
_project_heights:
    ld iy,0
    add iy,sp
    ld hl,(iy+3)
    ; The horizontal positive-X table holds the same reciprocals.
    push hl
    ld a,(iy+5)
    or a,a
    ld a,0
    jr z,.downReady
    ld de,0
    ex de,hl
    or a,a
    sbc hl,de
    inc a
.downReady:
    ld (_ray+26),a
    xor a,1
    ld (_ray+28),a
    ld a,l
    ld (_ray+25),a
    or a,a
    jr nz,.getStep
    ld hl,0
    ld (_ray+19),hl
    ld hl,6291456
    jr .first
.getStep:
    repeat 4
        add hl,hl
    end repeat
    ld de,_xs+232*16+3
    add hl,de
    ld hl,(hl)
    ld (_ray+19),hl
    ; Compute (delta*frac + 128) >> 8 using 8-bit products.
    ld a,(_ray+27)
    ld bc,0
    ld b,a
    ld c,l
    mlt bc
    ld de,0
    ld d,a
    ld e,h
    mlt de
    ld a,c
    add a,128
    ld a,b
    adc a,0
    ld hl,0
    ld l,a
    add hl,de
    ld a,(_ray+21)
    or a,a
    jr z,.fraction
    ld b,a
    ld a,(_ray+27)
    ld c,a
    mlt bc
    ld a,b
    ld de,0
    ld d,c
    add hl,de
    or a,a
    jr z,.fraction
    ld de,65536
.high:
    add hl,de
    dec a
    jr nz,.high
.fraction:
    ld a,(_ray+26)
    or a,a
    jr nz,.first
    ex de,hl
    ld hl,(_ray+19)
    sbc hl,de
.first:
    ld (_ray+16),hl
    pop hl
    repeat 4
        add hl,hl
    end repeat
    ex de,hl
    ld hl,(_eyeY)
    ld a,h
    ld (_rowFloor),a
    ; Each step is a multiple of 16. Dropping the low three eye
    ; bits before or after the additions gives the same floor.
    add hl,de
    macro level n
        local valid
        add hl,de
        ld a,h
        ; H can exceed 127 on upward rays. Check the upper byte.
        ld (.saved),hl
        ld a,(.saved+2)
        or a,a
        ld a,h
        jr z,valid
        xor a,a
    valid:
        ld (_levels+n),a
    end macro
    level 0
    level 1
    level 2
    level 3
    level 4
    ld bc,(_ray+19)
    ld hl,(_ray+16)
    ld de,(_launchT)
    or a,a
    sbc hl,de
    ld a,0
    jr nc,.arrived
.advance:
    inc a
    add hl,bc
    jr nc,.advance
.arrived:
    add hl,de
    ld (_afterY),hl
    ld e,a
    ld a,(_ray+26)
    or a,a
    ld a,e
    jr z,.mask
    neg
    push af
    ld hl,(_ray+16)
    ld de,(_limitT)
    or a,a
    sbc hl,de
    jr nc,.endFloor
    ld a,(_rowFloor)
.endStep:
    or a,a
    jr z,.store
    dec a
    add hl,bc
    jr nc,.endStep
.store:
    ld (_rowFloor),a
.endFloor:
    pop af
.mask:
    ld hl,0
    bit 7,a
    jr z,.positive
    dec hl
.positive:
    ld l,a
    ld (_jumpY),hl
    add a,6
    cp a,9
    jr nc,.outside
    ld hl,.masks
    ld de,0
    ld e,a
    add hl,de
    ld a,(hl)
    jr .done
.outside:
    ld a,255
.done:
    ld (_layerMask),a
    ret
.saved:
    dl 0
.masks:
    db 63,63,62,60,56,48,32,96,224
