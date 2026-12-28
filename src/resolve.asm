; Expand two hit rows into two scanlines. Keep both output pointers and
; cell counter in one bank. In the other, HL points into the tile, DE
; holds V/U, B is the face key and C is the lowest acceptable depth.
assume adl=1
section .text
public _resolve
extern _tallCell, _menuEdges, _zoom, _clipBar, _upper, _lower, _dest
_resolve:
    push ix
    xor a,a
    ld (.near+1),a
    ld ix,(_upper)
    ld iy,(_lower)
    ld de,(_dest)
    ; Patch the fifth store + increment to two NOPs on the 4px
    ; path. This runs from RAM and avoids four tests per cell.
    ld a,(_zoom)
    cp a,10
    jp nz,.normal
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
    ld a,(_tallCell)
    or a,a
    jr z,.middle
    ld hl,2560
.middle:
    add hl,de
    ld a,(_clipBar)
    ld c,a
    or a,a
    ld b,32
    jp z,.all
    ld b,9
    jp .all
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
    cp a,21
    jr nc,.coarse
    ld (.near+1),a
.coarse:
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
    ld a,(_tallCell)
    or a,a
    ld bc,1280
    jr z,.top
    ld bc,2240
.top:
    ldir
    ld hl,320
    add hl,de
    ex de,hl
    or a,a
    ld bc,1280
    jr z,.lower
    ld bc,1920
.lower:
    ldir
    jp .detail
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
    jp .detail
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

; Refine up to about two blocks of forward depth. Reuse
; the four DDA hits to sample the original 16x16 tile on a 4x4 grid.
; No new rays, row buffers or full-frame depth allocation.
.detail:
.near:
    ld a,0
    or a,a
    jp z,.return
    ld a,(_menuEdges)
    or a,a
    jp nz,.return
    exx
    push hl
    push de
    push bc
    exx
    ex af,af'
    push af
    ex af,af'
    ld ix,(_upper)
    ld iy,(_lower)
    ld hl,(_dest)
    ld a,(_zoom)
    ld de,0
    ld e,a
    ld b,40
    ld c,12
    cp a,8
    jr z,.range
    ld b,32
    ld c,10
.range:
    ld a,c
    ld (.bar+1),a
    add a,a
    sub a,6
    ld (.gap+1),a
    ld a,(_clipBar)
    or a,a
    jr nz,.test
    ld (.gap+1),a
.test:
    ; Ignore unavailable samples under the opaque hotbar.
    ld a,b
.bar:
    sub a,12
.gap:
    cp a,0
    jp c,.advance
    ld a,(ix+7)
    cp a,21
    jp nc,.advance
    ld a,(ix+1)
    or a,a
    jp z,.advance
    cp a,(ix+9)
    jp nz,.advance
    cp a,(iy+1)
    jp nz,.advance
    cp a,(iy+9)
    jp nz,.advance
    ; Reject a step even between two faces of identical material.
    ld a,(ix+7)
    sub a,3
    ld c,a
    macro continuous reg,off
        ld a,(reg+off+7)
        sub a,c
        cp a,7
        jp nc,.advance
    end macro
    continuous ix,8
    continuous iy,0
    continuous iy,8
    push bc
    push de
    push hl
    exx
    ld hl,(ix+4)
    ld de,(ix+2)
    ; Signed wrapped differences across tile seams. Keep a 1/4
    ; texel-step rounding bias small enough to preserve the outline.
    macro quarter reg,off,orig
        ld a,(reg+off)
        sub a,orig
        sra a
        inc a
        sra a
    end macro
    quarter ix,10,e
    ld c,a
    quarter ix,11,d
    ld b,a
    quarter iy,2,e
    ld (.downU+1),a
    quarter iy,3,d
    ld (.downV+1),a
    exx
    ld a,e
    cp a,10
    jr z,.ten
    call .line8
    call .line8
    call .line8
    call .line8
    jr .done
.ten:
    ld a,(_tallCell)
    or a,a
    jr z,.square
    call .line4
    call .line4
    call .line4
    call .line10a
    jr .done
.square:
    call .line10a
    call .line10b
    call .line10a
    call .line10b
.done:
    pop hl
    pop de
    pop bc
.advance:
    add hl,de
    lea ix,ix+8
    lea iy,iy+8
    dec b
    jp nz,.test
    ex af,af'
    pop af
    ex af,af'
    exx
    pop bc
    pop de
    pop hl
    exx
.return:
    pop ix
    ret
    ; HL,DE,BC hold three destination rows. The alternate bank
    ; carries the tile pointer, current UV and horizontal step.
    macro patchpixel width,rows
        exx
        ld a,e
        rrca
        rrca
        rrca
        rrca
        and a,15
        ld l,a
        ld a,d
        and a,240
        or a,l
        ld l,a
        ld a,(hl)
        ex af,af'
        ld a,e
        add a,c
        ld e,a
        ld a,d
        add a,b
        ld d,a
        ex af,af'
        exx
        repeat width
            ld (hl),a
            inc hl
            ld (de),a
            inc de
            if rows = 3
                ld (bc),a
                inc bc
            end if
        end repeat
    end macro
    macro patchline size,rows
        exx
        push de
        exx
        ld de,320
        ex de,hl
        add hl,de
        ex de,hl
        if rows = 3
            push hl
            ld hl,320
            add hl,de
            push hl
            pop bc
            pop hl
        end if
        patchpixel size,rows
        patchpixel 2,rows
        patchpixel size,rows
        patchpixel 2,rows
        ld de,320*rows-2*size-4
        add hl,de
        jp .down
    end macro
.line4:
    ; Repeat the last row of a three-line 10-pixel patch.
    call .line10a
    ld de,-320
    add hl,de
    push hl
    ld de,320
    add hl,de
    ex de,hl
    pop hl
    ld bc,10
    ldir
    ld de,630
    add hl,de
    ret
.line8:
    patchline 2,2
.line10a:
    patchline 3,3
.line10b:
    patchline 3,2
.down:
    exx
    pop de
    ld a,e
.downU:
    add a,0
    ld e,a
    ld a,d
.downV:
    add a,0
    ld d,a
    exx
    ret
