; eZ80 ADL. DDA distances are 2^18 / abs(direction), held in 24-bit registers.
; IX/IY reference X/Z descriptors during traversal and U/V axes on a hit.
; X/Z descriptors contain first, delta, stride, magnitude, face and fraction.
; Face bit zero doubles as the direction sign. Y uses the original layout.
assume adl=1
section .text
public _cast_row
public _rx, _rz
extern _incX, _incZ, _xs, _zs, _ray, _startCell, _line
extern _pixels, _limitT, _skyIndex, _faceTiles, _pickCell, _pickFace
extern _tailFloor, _targetCell, _pigDepth
extern _regions, _afterY, _layerMask, _jumpY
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
    ld hl,(_afterY)
    ld (.afterY+1),hl
    ld hl,(_jumpY)
    ld (.jumpY+1),hl
    ld a,(_picking)
    ld hl,.finished
    or a,a
    ld a,56 ; JR C (carry clear for in-range hits)
    jr nz,.pickMode
    ld a,24 ; JR
.pickMode:
    ld (.hitRoute),a
    jr nz,.setSky
    ; Only rows contributing to the animal depth grid store hit distances.
    ld hl,(_pigDepth)
    ld (.depth+1),hl
    ld de,0
    or a,a
    sbc hl,de
    ld a,.texture-.pick
    jr z,.normalHit
    ld a,.track-.pick
.normalHit:
    ld (.hitRoute+1),a
    ld hl,.fresh
    ld de,.write
    ld a,(_reconstruct)
    or a,a
    ld a,195
    jr z,.mode
    ld a,210
.mode:
    ld (.smooth),a
    jr z,.setColor
    ld hl,.sharing
    ld de,.sample
.setColor:
    ld (.color+1),de
.setSky:
    ld (.sky+1),hl
    ld a,(_rowFloor)
    dec a
    ld (.lowest+1),a
    ld a,(_tailFloor)
    ld (.floor+1),a
    ld a,(_layerMask)
    ld (.layer+1),a
    cp a,255
    ld a,32 ; jr nz
    jr nz,.normal
    ld a,24 ; jr
.normal:
    ld (.check),a
    ld hl,(_startCell)
    ld (.cell+1),hl
    ld hl,(_incX)
    ld (.nextX+1),hl
    ld hl,(_incZ)
    ld (.nextZ+1),hl
    ld a,(_ray+28)
    ld (.faceY+1),a
    ld hl,(_targetCell)
    ld (.target+1),hl
    ld hl,(_limitT)
    ld (.limit+1),hl
    ; Patch the loop back edge once per row. Enclosed views don't pay
    ; a per-ray dispatch cost. Only mixed rows read the height table.
    ; Specialize the unrolled distant probes once per row. A conditional
    ; JP C after the band check never fires (carry already branched).
    ; JP ends the series at the last useful depth.
    ld a,(_maxProbe)
    ld (.probeCount+1),a
    or a,a
    jr z,.noBands
    ld b,a
    macro patchBand slot
        local more
        ld a,(_levels+slot)
        ld (.height#slot+1),a
        dec b
        ld a,218
        jr nz,more
        ld a,195
    more:
        ld (.last#slot),a
    end macro
    patchBand 0
    patchBand 1
    patchBand 2
    patchBand 3
    patchBand 4
.noBands:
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
.lowest:
    ld a,0
    cp a,(hl)
    jp nc,.sky
.march:
    ld hl,(_rx+1)
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld ix,_xs-384
    ex de,hl
    add ix,de
    ld hl,(_rz+1)
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld iy,_zs-384
    ex de,hl
    add iy,de
    ; Index by signed endpoint offsets from the exact crossing tables.
    ld a,(ix+15)
    or a,(iy+15)
    exx
    ld bc,5*256
    ld c,a
    mlt bc
    ld hl,_regions
    add hl,bc
.layer:
    ld a,0
    and a,(hl)
.check:
    jr nz,.blocked
    inc hl
    ld a,(hl)
.floor:
    cp a,0
    jr nc,.inside
    exx
    jp .sky
.inside:
    inc hl
    ld hl,(hl)
.jumpY:
    ld de,0
    add hl,de
    ld bc,(ix+6)
    ld de,(iy+6)
    exx
    ld hl,(iy+12)
    ld de,(ix+12)
.afterY:
    ld bc,0
    xor a,a
    jr .loop
.blocked:
    ; Keep both horizontal strides in the second bank. Y is contiguous.
.cell:
    ld hl,0
    ld bc,(ix+6)
    ld de,(iy+6)
    exx
    ld hl,(iy)
    ld de,(ix)
.firstY:
    ld bc,0
    ; All step additions are below 2^24. Each air test leaves A=0,
    ; so OR (HL) loads the next cell and sets flags in one instruction.
    xor a,a
.loop:
    ; Carry after restoring HL is true iff the subtraction borrowed.
    sbc hl,de
    add hl,de
    jr nc,.xy
    xor a,a
.zy:
    sbc hl,bc
    add hl,bc
    jr nc,.y
    exx
    add hl,de
    or a,(hl)
    exx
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
    or a,(hl)
    exx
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
    or a,(hl)
    exx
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
    or a,(hl)
    exx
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
.faceY:
    ld c,0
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
.hitRoute:
    jr c,.texture
.pick:
    exx
    ld (_pickCell),hl
    exx
    ld (_pickT),de
    ld a,c
    ld (_pickFace),a
    jp .finished
.track:
    ld hl,(_pixels)
    push de
.depth:
    ld de,0
    add hl,de
    pop de
    ld (hl),d
.texture:
    ; HL' holds the cell actually hit, even for two adjacent equal blocks.
    ; A distinct material key prevents resolve from blending across edges.
    exx
.target:
    ld de,0
    or a,a
    sbc hl,de
    exx
    jr nz,.ordinary
    ld b,8 ; HIGHLIGHT, separate from the crafting table
.ordinary:
    ; B = material, C = face, DE = distance. Keep the tile and depth
    ; in the alternate bank while doing the two fixed-point products.
    ld a,c
    ld c,6
    mlt bc
    add a,c
    exx
    ld bc,3*256
    ld c,a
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
    ld e,a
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
    ld d,a
    and a,240
    or a,l
    ld l,a
    ld a,c
    cp a,106
    jr nc,.distant
.smooth:
    jp nc,.native
    ; L contains a UV index. Resolve replaces L for interpolated samples.
    ; Overlap the high bytes of the color/face and U/V stores.
    ld iy,(_line)
    ld a,c
    ld (iy+7),a
    ld c,(hl)
    ld (iy),bc
    ld (iy+2),de
    ld (iy+4),hl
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
    jp .finished
.sharing:
    ; Share a distant sample only after both rays miss the voxel grid.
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
.probeCount:
    ld a,0
    or a,a
    jp z,.mist
    ; Depths 12,18,... are integer multiples of one 6-block step.
    ; Keep X and Z positions and increments in separate register banks.
    ; Bits 8..12 wrap in the 32 x 32 map even for negative steps.
    macro position dir,base
        ld hl,(dir+1)
        rr h
        ld a,l
        rra
        ld b,a
        ld c,8
        mlt bc
        ld hl,-1024
        add hl,bc
        ex de,hl
        ld hl,(base)
        add hl,de
        exx
    end macro
    ld bc,0
    position _rx,_baseX
    ld bc,0
    position _rz,_baseZ
    macro probe slot
        add hl,de
        ld a,h
        and a,31
        ex af,af'
        exx
        add hl,de
        ld a,h
        and a,31
        ld c,a
        ld b,32
        mlt bc
        ex af,af'
        or a,c
        ld c,a
        ld ix,_relief
        add ix,bc
        exx
    .height#slot:
        ld a,0
        cp a,(ix)
        jp c,.band#slot
    .last#slot:
        jp c,.mist
    end macro
    probe 0
    probe 1
    probe 2
    probe 3
    probe 4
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
    ld a,(ix)
    rrca
    rrca
    rrca
    and a,3
    add a,b
.color:
    jp .write
.sample:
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
    ; Place accumulators in immediate operands. Each trailing NOP is
    ; the zero high byte of the 32-bit C store at the start of the row.
.accX:
    ld hl,0
    nop
.nextX:
    ld de,0
    add hl,de
    ld (_rx),hl
.accZ:
    ld hl,0
    nop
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

_rx := _cast_row.accX+1
_rz := _cast_row.accZ+1
