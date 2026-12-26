; eZ80 ADL. DDA distances are 2^18 / abs(direction), held in 24-bit registers.
; IX/IY reference X/Z descriptors directly. IX switches to scratch on a hit.
; X/Z descriptors contain first, delta, stride, magnitude, face and fraction.
; Face bit zero doubles as the direction sign. Y uses the original layout.
assume adl=1
section .text
public _cast_row
extern _rx, _rz, _incX, _incZ, _xs, _zs, _ray, _startCell, _line
extern _pixels, _limitT, _skyIndex, _faceTiles, _pickCell, _pickFace
extern _pickT, _picking, _zoom, _reconstruct

_cast_row:
    push ix
    ; Preserve the alternate register bank even for a one-ray pick.
    exx
    push hl
    push de
    push bc
    exx
.next:
    ; Fetch two descriptors. Y is constant across a screen row.
    ld hl, (_rx+1)
    push hl
    pop de
    add hl, hl
    add hl, de
    add hl, hl
    add hl, hl
    ld de, _xs
    add hl, de
    push hl
    pop ix
    ld hl, (_rz+1)
    push hl
    pop de
    add hl, hl
    add hl, de
    add hl, hl
    add hl, hl
    ld de, _zs
    add hl, de
    push hl
    pop iy
    ; Keep both horizontal strides in the second bank. Y is contiguous.
    exx
    ld hl,(_startCell)
    ld bc,(ix+6)
    ld de,(iy+6)
    exx
    ld hl,(iy)
    ld de,(ix)
    ld bc,(_ray+16)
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
    add hl,de
    ld a,(hl)
    exx
    or a,a
    jr nz,.hitZ
    push de
    ld de,(iy+3)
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
    ld a,(_ray+26)
    or a,a
    jr nz,.down
    inc hl
    jr .readY
.down:
    dec hl
.readY:
    ld a,(hl)
    exx
    or a,a
    jr nz,.hitY
    push hl
    ld hl,(_ray+19)
    add hl,bc
    push hl
    pop bc
    pop hl
    jr .loop
.hitZ:
    ld c,(iy+10)
    lea de,ix+9
    ld b,0
    jr .hit
.hitX:
    ld c,(ix+10)
    lea de,iy+9
    ld b,0
    jr .hit
.hitY:
    push bc
    pop hl
    ld bc,(_ray+28)
    lea de,ix+9
    ld b,1
.hit:
    cp a,255
    jp z,.sky
    ld ix,_ray
    ld (ix+48),a
    ld (ix+49),c
    ld (ix+51),de
    ld de,_ray+25
    bit 0,b
    jr z,.vready
    lea de,iy+9
.vready:
    ld (ix+58),de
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
    ld (ix+64),h
    srl h
    rr l
    srl h
    rr l
    ld (ix+54),hl
    ld de,(ix+51)
    call .coord
    ld (ix+61),a
    rrca
    rrca
    rrca
    rrca
    and a,15
    ld (ix+57),a
    ld de,(ix+58)
    call .coord
    cpl
    ld (ix+62),a
    and a,240
    or a,(ix+57)
    ld (ix+57),a
    ; 6 pointers per block, three bytes each.
    ld bc,0
    ld b,6
    ld c,(ix+48)
    mlt bc
    ld a,(ix+49)
    add a,c
    ld (ix+63),a
    ld c,a
    ld b,3
    mlt bc
    ld hl,_faceTiles
    add hl,bc
    ld hl,(hl)
    ld a,(_reconstruct)
    or a,a
    jr z,.native
    ; Store color, material and face, U, V, shaded tile pointer, depth.
    push hl
    ld l,(ix+57)
    ld a,(hl)
    ld hl,(_line)
    ld (hl),a
    inc hl
    ld a,(ix+63)
    ld (hl),a
    inc hl
    ld a,(ix+61)
    ld (hl),a
    inc hl
    ld a,(ix+62)
    ld (hl),a
    inc hl
    pop bc
    ld (hl),bc
    inc hl
    inc hl
    inc hl
    ld a,(ix+64)
    ld (hl),a
    inc hl
    jp .donepixel
.native:
    ld l,(ix+57)
    ld a,(hl)
    jp .write
.coord:
    ; fractional coordinate = origin + signed(dir)*(t>>2)/256.
    ; Only product bits 8..15 are needed. eZ80 MLT is 8x8.
    ex de,hl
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
    ret
.sky:
    ld a,(_picking)
    or a,a
    jp nz,.finished
    ld a,(_reconstruct)
    or a,a
    jr z,.flatSky
    ld hl,(_line)
    ld a,(_skyIndex)
    ld (hl),a
    inc hl
    ld (hl),0
    ld de,7
    add hl,de
    jr .donepixel
.flatSky:
    ld a,(_skyIndex)
.write:
    ld hl,(_line)
    ld (hl),a
    inc hl
    ld b,a
    ld a,(_zoom)
    ld (hl),b
    inc hl
    cp a,2
    jr z,.donepixel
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
