; Expand one pair of hit rows into two scanlines. Each sample spans 4 LCD pixels.
; Axes wrap at 256. Signed byte subtraction picks the shorter path across a seam.
assume adl=1
section .text
public _resolve
extern _upper, _lower, _dest
_resolve:
    push ix
    ld ix,(_upper)
    ld iy,(_lower)
    ld de,(_dest)
    ld bc,0
    ld b,40
.cell:
    ld a,(ix)
    ld (de),a
    inc de
    ld (de),a
    inc de
    ld (de),a
    inc de
    ld (de),a
    inc de
    ld a,(ix+1)
    or a,a
    jp z,.background
    cp a,(ix+9)
    jr nz,.flat1
    ld a,(ix+15)
    sub a,(ix+7)
    add a,14
    cp a,29
    jr nc,.flat1
    ld a,(ix+10)
    sub a,(ix+2)
    sra a
    add a,(ix+2)
    rrca
    rrca
    rrca
    rrca
    and a,15
    ld c,a
    ld a,(ix+11)
    sub a,(ix+3)
    sra a
    add a,(ix+3)
    and a,240
    or a,c
    ld hl,(ix+4)
    ld l,a
    ld a,(hl)
    jr .out1
.flat1:
    ld a,(ix)
.out1:
    ld (de),a
    inc de
    ld (de),a
    inc de
    ld (de),a
    inc de
    ld (de),a
    inc de
    ld hl,1272
    add hl,de
    ex de,hl
    ld a,(ix+1)
    or a,a
    jr z,.flat2
    cp a,(iy+1)
    jr nz,.flat2
    ld a,(iy+7)
    sub a,(ix+7)
    add a,14
    cp a,29
    jr nc,.flat2
    ld a,(iy+2)
    sub a,(ix+2)
    sra a
    add a,(ix+2)
    rrca
    rrca
    rrca
    rrca
    and a,15
    ld c,a
    ld a,(iy+3)
    sub a,(ix+3)
    sra a
    add a,(ix+3)
    and a,240
    or a,c
    ld hl,(ix+4)
    ld l,a
    ld a,(hl)
    jr .out2
.flat2:
    ld a,(ix)
.out2:
    ld (de),a
    inc de
    ld (de),a
    inc de
    ld (de),a
    inc de
    ld (de),a
    inc de
    ld a,(ix+1)
    or a,a
    jr z,.flat3
    cp a,(iy+9)
    jr nz,.flat3
    ld a,(iy+15)
    sub a,(ix+7)
    add a,14
    cp a,29
    jr nc,.flat3
    ld a,(iy+10)
    sub a,(ix+2)
    sra a
    add a,(ix+2)
    rrca
    rrca
    rrca
    rrca
    and a,15
    ld c,a
    ld a,(iy+11)
    sub a,(ix+3)
    sra a
    add a,(ix+3)
    and a,240
    or a,c
    ld hl,(ix+4)
    ld l,a
    ld a,(hl)
    jr .out3
.flat3:
    ; Favor a matching pair across the opposite diagonal at silhouettes.
    ld a,(iy+1)
    cp a,(ix+9)
    ld a,(iy)
    jr z,.out3
    ld a,(ix)
.out3:
    ld (de),a
    inc de
    ld (de),a
    inc de
    ld (de),a
    inc de
    ld (de),a
    inc de
    ld hl,-1280
    add hl,de
    ex de,hl
    lea ix,ix+8
    lea iy,iy+8
    dec b
    jp nz,.cell
    ; The two synthesized scanlines seed four identical rows each.
    ; Forward overlap repeats each row in a single transfer.
    ld hl,(_dest)
    ld de,320
    add hl,de
    ex de,hl
    ld hl,(_dest)
    ld bc,960
    ldir
    ld hl,320
    add hl,de
    ex de,hl
    ld bc,960
    ldir
    pop ix
    ret

.background:
    ; A sky/relief sample needs the same color for the first three
    ; subpixels. The diagonal still uses the original silhouette rule.
    ld a,(ix)
    repeat 4
        ld (de),a
        inc de
    end repeat
    ld hl,1272
    add hl,de
    ex de,hl
    repeat 4
        ld (de),a
        inc de
    end repeat
    jp .flat3
