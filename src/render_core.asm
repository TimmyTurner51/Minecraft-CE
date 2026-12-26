; eZ80 ADL. DDA distances are 2^18 / abs(direction), held in 24-bit registers.
; IX points to per-ray scratch. Alternate HL walks the padded 18^3 grid.
; X/Y/Z descriptors at 0/16/32: first, delta, stride, abs(dir), negative,
; origin fraction, face, padding. All 24-bit values little endian.
assume adl=1
section .text
public _cast_row
extern _rx, _rz, _incX, _incZ, _xs, _zs, _ray, _startCell, _line
extern _pixels, _limitT, _skyIndex, _faceTiles, _pickCell, _pickFace
extern _pickT, _picking, _zoom

_cast_row:
    push ix
    ; Preserve the alternate register bank even for a one-ray pick.
    exx
    push hl
    push de
    push bc
    exx
    ld ix, _ray
.next:
    ; Fetch two descriptors. Y is constant across a screen row.
    ld hl, (_rx+1)
    add hl, hl
    add hl, hl
    add hl, hl
    add hl, hl
    ld de, _xs
    add hl, de
    lea de, ix
    ld bc, 13
    ldir
    ld hl, (_rz+1)
    add hl, hl
    add hl, hl
    add hl, hl
    add hl, hl
    ld de, _zs
    add hl, de
    lea de, ix+32
    ld bc, 13
    ldir
    ; The second bank holds cell address + X/Y strides, not distances.
    ; The most common forward step (Z) is just inc/dec HL.
    exx
    ld hl,(_startCell)
    ld bc,(ix+6)
    ld de,(ix+22)
    exx
    ld hl,(ix+32)
    ld de,(ix)
    ld bc,(ix+16)
.loop:
    ; Carry after restoring HL is true iff the subtraction borrowed.
    or a,a
    sbc hl,de
    add hl,de
    jr nc,.xy
    or a,a
    sbc hl,bc
    add hl,bc
    jr nc,.y
    exx
    bit 0,(ix+42)
    jr nz,.back
    inc hl
    jr .readZ
.back:
    dec hl
.readZ:
    ld a,(hl)
    exx
    or a,a
    jr nz,.hitZ
    push de
    ld de,(ix+35)
    add hl,de
    pop de
    jr .loop
.xy:
    ex de,hl
    or a,a
    sbc hl,bc
    add hl,bc
    jr nc,.yExchange
    exx
    add hl,bc
    ld a,(hl)
    exx
    or a,a
    jr nz,.hitX
    push bc
    ld bc,(ix+3)
    add hl,bc
    pop bc
    ex de,hl
    jr .loop
.yExchange:
    ex de,hl
.y:
    exx
    add hl,de
    ld a,(hl)
    exx
    or a,a
    jr nz,.hitY
    push hl
    ld hl,(ix+19)
    add hl,bc
    push hl
    pop bc
    pop hl
    jr .loop
.hitZ:
    ld c,(ix+44)
    ld de,9
    ld b,25
    jr .hit
.hitX:
    ld c,(ix+12)
    ld de,41
    ld b,25
    jr .hit
.hitY:
    push bc
    pop hl
    ld c,(ix+28)
    ld de,9
    ld b,41
.hit:
    ; A = block, C = face. 255 marks the outside of the chunk.
    cp a,255
    jp z,.sky
    ld (ix+48),a
    ld (ix+49),c
    ld (ix+50),b
    ld (ix+51),de
    ld de,(_limitT)
    or a,a
    sbc hl,de
    jp nc,.sky
    add hl,de
    ld a,(_picking)
    or a,a
    jr z,.texture
    exx
    ld (_pickCell),hl
    exx
    ld (_pickT),hl
    ld a,c
    ld (_pickFace),a
    jp .finished
.texture:
    srl h
    rr l
    srl h
    rr l
    ld (ix+54),hl
    ld de,(ix+51)
    call .coord
    and a,15
    ld (ix+57),a
    ld de,0
    ld e,(ix+50)
    call .coord
    cpl
    and a,15
    rlca
    rlca
    rlca
    rlca
    or a,(ix+57)
    ld (ix+57),a
    ; 6 pointers per block, three bytes each.
    ld bc,0
    ld b,6
    ld c,(ix+48)
    mlt bc
    ld a,(ix+49)
    add a,c
    ld c,a
    ld b,3
    mlt bc
    ld hl,_faceTiles
    add hl,bc
    ld hl,(hl)
    ld de,0
    ld e,(ix+57)
    add hl,de
    ld a,(hl)
    jr .write
.coord:
    ; fractional coordinate = origin + signed(dir)*(t>>2)/256.
    ; Only product bits 8..15 are needed. eZ80 MLT is 8x8.
    lea hl,ix
    add hl,de
    ld b,(hl)
    ld d,b
    ld c,(ix+54)
    ld e,(ix+55)
    mlt bc
    mlt de
    ld a,b
    add a,e
    inc hl
    bit 0,(hl)
    jr z,.positive
    cpl
.positive:
    inc hl
    add a,(hl)
    rrca
    rrca
    rrca
    rrca
    ret
.sky:
    ld a,(_picking)
    or a,a
    jr nz,.finished
    ld a,(_skyIndex)
.write:
    ld hl,(_line)
    ld (hl),a
    inc hl
    ld b,a
    ld a,(_zoom)
    cp a,1
    jr z,.donepixel
    ld (hl),b
    inc hl
    cp a,2
    jr z,.donepixel
    ld (hl),b
    inc hl
    ld (hl),b
    inc hl
    cp a,4
    jr z,.donepixel
    ld (hl),b
    inc hl
    cp a,5
    jr z,.donepixel
    ld (hl),b
    inc hl
    ld (hl),b
    inc hl
    ld (hl),b
    inc hl
.donepixel:
    ld (_line),hl
    ld hl,(_rx)
    ld de,(_incX)
    add hl,de
    ld (_rx),hl
    ld hl,(_rz)
    ld de,(_incZ)
    add hl,de
    ld (_rz),hl
    ld hl,(_pixels)
    dec hl
    ld (_pixels),hl
    ld a,h
    or a,l
    jp nz,.next
.finished:
    exx
    pop bc
    pop de
    pop hl
    exx
    pop ix
    ret

