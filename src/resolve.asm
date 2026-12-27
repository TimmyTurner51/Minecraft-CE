; Expand two hit rows into two scanlines. Keep both output pointers and
; cell counter in one bank. In the other, HL points into the tile, DE
; holds V/U, B is the face key and C is the lowest acceptable depth.
assume adl=1
section .text
public _resolve
extern _clipBar, _upper, _lower, _dest
_resolve:
    push ix
    ld ix,(_upper)
    ld iy,(_lower)
    ld de,(_dest)
    ld hl,1280
    add hl,de
    ld a,(_clipBar)
    ld c,a
    or a,a
    ld b,40
    jr z,.all
    ld b,11
.all:
    exx
    push hl
    push de
    push bc
    exx
    macro stripe pair
        repeat 4
            ld (pair),a
            inc pair
        end repeat
    end macro
    ; Midpoint wraps along the shortest signed path across a seam.
    macro blend row,offset,fallback
        ld a,(row+offset+1)
        cp a,b
        jr nz,fallback
        ld a,(row+offset+7)
        sub a,c
        cp a,29
        jr nc,fallback
        ld a,(row+offset+2)
        sub a,e
        sra a
        add a,e
        rrca
        rrca
        rrca
        rrca
        and a,15
        ld l,a
        ld a,(row+offset+3)
        sub a,d
        sra a
        add a,d
        and a,240
        or a,l
        ld l,a
        ld a,(hl)
    end macro
.cell:
    ld a,(ix)
    stripe de
    exx
    ld a,(ix+1)
    or a,a
    jp z,.background
    ld b,a
    ld a,(ix+7)
    sub a,14
    ld c,a
    ld de,(ix+2)
    ld hl,(ix+4)
    blend ix,8,.flat1
    jr .out1
.flat1:
    ld a,(ix)
.out1:
    exx
    stripe de
    exx
    blend iy,0,.flat2
    jr .out2
.flat2:
    ld a,(ix)
.out2:
    exx
    stripe hl
    exx
    blend iy,8,.flat3
    jr .out3
.flat3:
    ; Preserve the opposite diagonal at silhouettes.
    ld a,(iy+1)
    cp a,(ix+9)
    ld a,(iy)
    jr z,.out3
    ld a,(ix)
.out3:
    exx
    stripe hl
    lea ix,ix+8
    lea iy,iy+8
    dec b
    jp nz,.cell
    dec c
    jr nz,.finished
    ; Skip cells 11 through 28 on the three completely covered rows.
    ld bc,144
    add hl,bc
    ex de,hl
    add hl,bc
    ex de,hl
    add ix,bc
    add iy,bc
    ld b,11
    jp .cell
.finished:
    exx
    pop bc
    pop de
    pop hl
    exx
    ; DE is already one row past the first source. HL points one
    ; row past the second. Forward overlap repeats each source row.
    ld hl,(_dest)
    ld a,(_clipBar)
    or a,a
    jp nz,.strips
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
    exx
    ld a,(ix)
    stripe de
    stripe hl
    exx
    jp .flat3

.strips:
    ; Only the two 88-pixel strips are visible alongside the bar.
    ; For three successive copies the previous line becomes the source.
    macro advance count
        ld bc,count
        add hl,bc
        ex de,hl
        add hl,bc
        ex de,hl
    end macro
    macro strip
        ld bc,88
        ldir
        advance 144
        ld bc,88
        ldir
    end macro
    repeat 3
        strip
    end repeat
    advance 320
    repeat 3
        strip
    end repeat
    pop ix
    ret
