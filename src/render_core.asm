; eZ80 ADL. DDA distances are 2^18 / abs(direction), held in 24-bit registers.
; IX/IY reference X/Z descriptors during traversal and U/V axes on a hit.
; X/Z descriptors contain first, delta, stride, magnitude, face and fraction.
; Face bit zero doubles as the direction sign. Y uses the original layout.
assume adl=1
section .text
public _cast_row
extern _rx, _rz, _incX, _incZ, _xs, _zs, _ray, _startCell, _line
extern _pixels, _limitT, _skyIndex, _faceTiles, _pickCell, _pickFace
extern _caps, _rowFloor
extern _tones, _maxProbe, _emptyRow
extern _relief, _levels, _baseX, _baseZ, _haze
extern _pickT, _picking, _zoom, _reconstruct

_cast_row:
    push ix
    ex af,af'
    push af
    ex af,af'
    ; The program runs from RAM. Select INC HL or DEC HL once per row,
    ; before entering the DDA, instead of loading the Y sign every step.
    ld a,(_ray+26)
    rlca
    rlca
    rlca
    add a,35
    ld (.ystep),a
    ld (.ystepX),a
    ; Keep row constants in the operands of their consumers. Each use
    ; then fetches only the immediate instead of a pointer and RAM data.
    ld hl,(_ray+19)
    ld (.deltaY+1),hl
    ld (.deltaYX+1),hl
    ld hl,(_ray+16)
    ld (.firstY+1),hl
    ld hl,(_startCell)
    ld (.cell+1),hl
    ld hl,(_incX)
    ld (.nextX+1),hl
    ld hl,(_incZ)
    ld (.nextZ+1),hl
    ld hl,(_limitT)
    ld (.limit+1),hl
    ; Patch the loop back edge once per row. Enclosed views don't pay
    ; a per-ray dispatch cost. Only mixed rows read the height table.
    ld a,(_emptyRow)
    ld hl,.march
    or a,a
    jr z,.route
    ld hl,.test
    dec a
    jr z,.route
    ld hl,.sky
.route:
    ld (.repeat+1),hl
    ; Preserve the alternate register bank even for a one-ray pick.
    exx
    push hl
    push de
    push bc
    exx
    jp (hl)
.test:
    ; Signed directions are biased by 256. Use the upper four bits of
    ; each 9-bit component to select a conservative XZ rectangle.
    ld hl,(_rx+1)
    rr h
    ld a,l
    rra
    and a,240
    ld b,a
    ld hl,(_rz+1)
    rr h
    ld a,l
    rra
    rrca
    rrca
    rrca
    rrca
    and a,15
    or a,b
    ld de,0
    ld e,a
    ld hl,_caps
    add hl,de
    ld a,(_rowFloor)
    dec a
    cp a,(hl)
    jp nc,.sky
.march:
    ld hl,(_rx+1)
    ld de,0
    ld d,h
    ld e,l
    add hl,hl
    add hl,de
    add hl,hl
    add hl,hl
    ld ix,_xs-288
    ex de,hl
    add ix,de
    ld hl,(_rz+1)
    ld d,h
    ld e,l
    add hl,hl
    add hl,de
    add hl,hl
    add hl,hl
    ld iy,_zs-288
    ex de,hl
    add iy,de
    ; Keep both horizontal strides in the second bank. Y is contiguous.
    exx
.cell:
    ld hl,0
    ld bc,(ix+6)
    ld de,(iy+6)
    exx
    ld hl,(iy)
    ld de,(ix)
.firstY:
    ld bc,0
    ; All step additions are below 2^24 so they leave carry clear.
    or a,a
.loop:
    ; Carry after restoring HL is true iff the subtraction borrowed.
    sbc hl,de
    add hl,de
    jr nc,.xy
    or a,a
.zy:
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
.xyAgain:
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
    ; A Y crossing leaves the X/Z ordering unchanged. Resume directly
    ; at the comparison that won. HL remains the nearer horizontal time.
.yExchange:
    exx
.ystepX:
    inc hl
    ld a,(hl)
    exx
    or a,a
    jr nz,.hitY
    push hl
.deltaYX:
    ld hl,0
    add hl,bc
    push hl
    pop bc
    pop hl
    jr .xyAgain
.y:
    exx
.ystep:
    inc hl
    ld a,(hl)
    exx
    or a,a
    jr nz,.hitY
    push hl
.deltaY:
    ld hl,0
    add hl,bc
    push hl
    pop bc
    pop hl
    jr .zy
.hitZ:
    cp a,255
    jp z,.sky
    ld c,(iy+10)
    ld iy,_ray+16
    jr .hit
.hitX:
    cp a,255
    jp z,.sky
    ld c,(ix+10)
    lea ix,iy
    ld iy,_ray+16
    jr .hit
.hitY:
    cp a,255
    jp z,.sky
    push bc
    pop hl
    ld bc,(_ray+28)
.hit:
    ; IX and IY already identify the two texture axes. The alternate
    ; registers are free after traversal except HL' for the block pick.
    ld b,a
    ex de,hl
.limit:
    ld hl,0
    or a,a
    sbc hl,de
    jp c,.sky
    jp z,.sky
    ld a,(_picking)
    or a,a
    jr z,.texture
    exx
    ld (_pickCell),hl
    exx
    ld (_pickT),de
    ld a,c
    ld (_pickFace),a
    jp .finished
.draw:

.texture:
    ; B = material, C = face, DE = distance. Keep the tile and depth
    ; in the alternate bank while doing the two fixed-point products.
    ld a,c
    ld c,6
    mlt bc
    add a,c
    exx
    ld bc,0
    ld c,a
    ld b,3
    mlt bc
    ld hl,_faceTiles
    add hl,bc
    ld hl,(hl)
    ld b,a
    exx
    ld a,d
    exx
    ld c,a
    exx
    srl d
    rr e
    srl d
    rr e
    macro coord axis
        local positive
        ld b,(axis+9)
        ld h,b
        ld c,e
        ld l,d
        mlt bc
        mlt hl
        ld a,b
        add a,l
        bit 0,(axis+10)
        jr z,positive
        cpl
    positive:
        add a,(axis+11)
    end macro
    coord ix
    exx
    ld d,a
    rrca
    rrca
    rrca
    rrca
    and a,15
    ld l,a
    exx
    coord iy
    cpl
    exx
    ld e,a
    and a,240
    or a,l
    ld l,a
    ld a,c
    cp a,106
    jr nc,.distant
    ld a,(_reconstruct)
    or a,a
    jr z,.native
    ; L contains a UV index. Resolve replaces L for interpolated samples.
    ld iy,(_line)
    ld a,(hl)
    ld (iy),a
    ld (iy+1),b
    ld (iy+2),d
    ld (iy+3),e
    ld (iy+4),hl
    ld (iy+7),c
    exx
    lea hl,iy+8
    jp .donepixel
.native:
    ld a,(hl)
    exx
    jp .write
.distant:
    ; Sample the same texture through three progressively hazier ramps.
    ; Skip interpolation for these small faces at the edge of the cache.
    ld a,(hl)
    exx
    ld hl,_tones-32
    ld de,0
    ld e,a
    add hl,de
    ld a,(hl)
    ld b,a
    ; The distance high byte is still in C' after switching banks.
    exx
    ld a,c
    exx
    cp a,120
    ld a,b
    jp c,.color
    add a,21
    ld b,a
    exx
    ld a,c
    exx
    cp a,135
    ld a,b
    jp c,.color
    add a,21
    jp .color
.sky:
    ld a,(_picking)
    or a,a
    jp nz,.finished
    ; The silhouette still gets full DDA coverage. On the move, two
    ; neighboring misses can share one distant sample within a row.
    ld a,(_reconstruct)
    or a,a
    jr z,.fresh
    ld a,(_pixels)
    and a,1
    jr nz,.fresh
    ld hl,(_line)
    ld de,-8
    add hl,de
    ld a,(hl)
    cp a,160
    jr c,.prevSky
    cp a,184
    jp c,.color
    jr .fresh
.prevSky:
    cp a,32
    jp c,.color
.fresh:
    ; Recover direction from the fixed point horizontal accumulators.
    ld a,(_maxProbe)
    or a,a
    jp z,.mist
    ld hl,(_rx+1)
    srl h
    rr l
    ld d,l
    ld hl,(_rz+1)
    srl h
    rr l
    ld e,l
    ld bc,0
    ld ix,(_baseX)
    ld iy,(_baseZ)
    ; (dir/2+128) * depth*4/3 gives the fixed point map offset.
    ; Use bits 8..12 of the product, with wrapping modulo 32.
    macro probe multiplier,slot
        ld b,d
        ld c,multiplier
        mlt bc
        lea hl,ix
        add hl,bc
        ld a,h
        sub a,multiplier/2
        and a,31
        ex af,af'
        ld b,e
        ld c,multiplier
        mlt bc
        lea hl,iy
        add hl,bc
        ld a,h
        sub a,multiplier/2
        and a,31
        ld c,a
        ld b,32
        mlt bc
        ex af,af'
        or a,c
        ld c,a
        ld hl,_relief
        add hl,bc
        ld a,(_levels+slot)
        cp a,(hl)
        jp c,.band#slot
        ld a,(_maxProbe)
        cp a,slot+1
        jp z,.mist
    end macro
    probe 16,0
    probe 24,1
    probe 32,2
    probe 40,3
    probe 48,4
.mist:
    ld a,(_haze)
    jr .color
.band0:
    ld b,164
    jr .shade
.band1:
    ld b,168
    jr .shade
.band2:
    ld b,172
    jr .shade
.band3:
    ld b,176
    jr .shade
.band4:
    ld b,180
.shade:
    ld a,(hl)
    rrca
    rrca
    rrca
    and a,3
    add a,b
.color:
    ld b,a
    ld a,(_reconstruct)
    or a,a
    ld a,b
    jr z,.write
    ld hl,(_line)
    ld (hl),a
    inc hl
    ld (hl),0
    ld de,7
    add hl,de
    jr .donepixel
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
.nextX:
    ld de,0
    add hl,de
    ld (_rx),hl
    ld hl,(_rz)
.nextZ:
    ld de,0
    add hl,de
    ld (_rz),hl
    ld hl,_pixels
    dec (hl)
.repeat:
    jp nz,.march
.finished:
    exx
    pop bc
    pop de
    pop hl
    exx
    ex af,af'
    pop af
    ex af,af'
    pop ix
    ret
