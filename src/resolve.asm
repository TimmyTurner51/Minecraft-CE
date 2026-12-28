; Expand two hit rows into two scanlines. Keep both output pointers and
; cell counter in one bank. In the other, HL points into the tile, DE
; holds V/U, B is the face key and C is the lowest acceptable depth.
assume adl=1
section .text
public _resolve
extern _zoom, _clipBar, _upper, _lower, _dest
_resolve:
    push ix
    ld ix,(_upper)
    ld iy,(_lower)
    ld de,(_dest)
    ; Patch the fifth store + increment to two NOPs on the 4px
    ; path. This runs from RAM and avoids four tests per cell.
    ld a,(_zoom)
    cp a,10
    jr nz,.normal
    ld a,012h
    ld (.d1),a
    ld (.d2),a
    ld (.d3),a
    inc a
    ld (.d1+1),a
    ld (.d2+1),a
    ld (.d3+1),a
    ld a,077h
    ld (.h1),a
    ld (.h2),a
    ld (.h3),a
    ld a,023h
    ld (.h1+1),a
    ld (.h2+1),a
    ld (.h3+1),a
    ld hl,1600
    add hl,de
    ld a,(_clipBar)
    ld c,a
    or a,a
    ld b,32
    jr z,.all
    ld b,9
    jr .all
.normal:
    xor a,a
    ld (.d1),a
    ld (.d2),a
    ld (.d3),a
    ld (.d1+1),a
    ld (.d2+1),a
    ld (.d3+1),a
    ld (.h1),a
    ld (.h2),a
    ld (.h3),a
    ld (.h1+1),a
    ld (.h2+1),a
    ld (.h3+1),a
    ; The final menu row has only four visible lines. Store the
    ; unused second line in the area the first LDIR will overwrite.
    ld a,(_clipBar)
    cp a,2
    jr nz,.full
    ld hl,320
    add hl,de
    ld bc,40*256
    jr .all
.full:
    ld hl,1280
    add hl,de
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
    macro stripe pair,extra
        repeat 4
            ld (pair),a
            inc pair
        end repeat
    extra:
        ld (pair),a
        inc pair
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
    stripe de,.d1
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
    stripe de,.d2
    exx
    blend iy,0,.flat2
    jr .out2
.flat2:
    ld a,(ix)
.out2:
    exx
    stripe hl,.h1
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
    stripe hl,.h2
    lea ix,ix+8
    lea iy,iy+8
    dec b
    jp nz,.cell
    dec c
    jr nz,.finished
    ld a,(_zoom)
    cp a,10
    jr nz,.skip18
    ; Skip 14 cells. Both side strips are 90 pixels wide.
    ld bc,140
    add hl,bc
    ex de,hl
    add hl,bc
    ex de,hl
    ld bc,112
    add ix,bc
    add iy,bc
    ld b,9
    jp .cell
.skip18:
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
    ld a,(_zoom)
    cp a,10
    jr nz,.four
    ld bc,1280
    ldir
    ld hl,320
    add hl,de
    ex de,hl
    ld bc,1280
    ldir
    pop ix
    ret
.four:
    ld a,(_clipBar)
    cp a,2
    jr nz,.complete
    ld bc,960
    ldir
    pop ix
    ret
.complete:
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
    stripe de,.d3
    stripe hl,.h3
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
