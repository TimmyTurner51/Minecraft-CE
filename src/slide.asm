; Slide 29 interior columns along Y, leaving both sentinel bytes intact.
; Stack after push ix: v, bounds, lo, hi, n, signed shift, x, z.
; IX is the argument frame. IY walks the original [height|flags,top].
assume adl=1
section .text
public _slide
extern _profile, _special_slice
_slide:
    push ix
    ld ix,0
    add ix,sp
    ld iy,(ix+9)
    ld de,(ix+6)
    ld hl,(ix+27)
    ld (.z+1),hl
    ld a,29
    ld (.left+1),a
    ld a,22
    sub a,(ix+18)
    ld (.keep+1),a
    ld (.keepUp+1),a
.loop:
    push de
    ld a,(iy)
    or a,a
    jp z,.next
    ld hl,(ix+21)
    add hl,de
    bit 7,(ix+23)
    jr z,.up
    ; Descending. Copy from the top to allow overlapping ranges.
    ld bc,21
    add hl,bc
    ex de,hl
    add hl,bc
    ex de,hl
.keep:
    ld bc,0
    lddr
    pop de
    push de
    jr .fill
.up:
.keepUp:
    ld bc,0
    ldir
.fill:
    ld a,(ix+12)
    cp a,27
    jr c,.deep
.surface:
    bit 6,(iy)
    jr z,.plain
    cp a,(iy+1)
    jr c,.check
    jr z,.check
    jr .plain
.check:
    ; A custom column may include leaves embedded in a hillside.
    bit 7,(iy)
    jr nz,.special
    ld a,(iy)
    and a,63
    cp a,(ix+15)
    jr c,.special
    jr z,.special
.plain:
    ld hl,_profile+58
    ld bc,(ix+12)
    add hl,bc
    ld a,(iy)
    and a,63
    ld c,a
    sbc hl,bc
    ld bc,(ix+18)
    ldir
    jr .next
.deep:
    ; Only the generator knows where the underground hollows cross.
    ld a,(iy)
    and a,63
    sub a,12
    srl a
    cp a,(ix+15)
    jr c,.maybe
    jr z,.maybe
    jr .plain
.maybe:
    add a,3
    cp a,(ix+12)
    ld a,(ix+12)
    jr c,.surface
.special:
    push iy
    push de
    ld hl,(ix+18)
    push hl
    ld hl,(ix+12)
    push hl
    ld hl,0
    ld a,(iy)
    and a,63
    ld l,a
    push hl
.z:
    ld hl,0
    push hl
    ld hl,(ix+24)
    push hl
    call _special_slice
    lea hl,ix-6
    ld sp,hl
    pop iy
.next:
    pop hl
    ld de,24
    add hl,de
    ex de,hl
    lea iy,iy+2
    ld hl,(.z+1)
    inc hl
    ld (.z+1),hl
.left:
    ld a,0
    dec a
    ld (.left+1),a
    jp nz,.loop
    pop ix
    ret
