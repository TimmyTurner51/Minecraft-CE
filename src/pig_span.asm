; Nearest-neighbour scanline with an 8-pixel terrain Z test.
; Primary HL = source U, DE = signed increment. Alternate BC = output,
; DE = texel offset. IX walks the terrain depth grid.
assume adl=1
section .text
public _pig_span
extern _pigOut,_pigMap,_pigDistance,_pigTex,_pigU,_pigDU,_pigX,_pigN
_pig_span:
    push ix
    exx
    push bc
    push de
    push hl
    ld bc,(_pigOut)
    ld de,0
    exx
    ld hl,(_pigMap)
    ld a,(_pigDistance)
    ld (.distance+1),a
    ld a,(_pigX+1)
    rra
    ld a,(_pigX)
    rra
    srl a
    srl a
    ld de,0
    ld e,a
    add hl,de
    push hl
    pop ix
    ld a,(_pigX)
    and a,7
    ld c,a
    ld hl,(_pigU)
    ld de,(_pigDU)
    ld a,(_pigN)
    ld b,a
.check:
    ld a,(ix)
.distance:
    cp a,0
    jr c,.hidden
    ld a,h
    cp a,28
    jr nc,.hidden
    exx
    ld e,a
    ld hl,(_pigTex)
    add hl,de
    ld a,(hl)
    or a,a
    jr z,.skip
    ld (bc),a
.skip:
    inc bc
    exx
    jr .next
.hidden:
    exx
    inc bc
    exx
.next:
    add hl,de
    inc c
    bit 3,c
    jr z,.same
    inc ix
    ld c,0
.same:
    djnz .check
    exx
    pop hl
    pop de
    pop bc
    exx
    pop ix
    ret

; Moving view. Expand a sample to 2x2 and share the depth check.
public _pig_pairs
_pig_pairs:
    push ix
    ld hl,(_pigTex)
    ld (.tex+1),hl
    exx
    push bc
    push de
    push hl
    ld bc,(_pigOut)
    ld de,0
    exx
    ld hl,(_pigMap)
    ld a,(_pigDistance)
    ld (.distance+1),a
    ld a,(_pigX+1)
    rra
    ld a,(_pigX)
    rra
    srl a
    srl a
    ld de,0
    ld e,a
    add hl,de
    push hl
    pop ix
    ld a,(_pigX)
    srl a
    and a,3
    ld c,a
    ld hl,(_pigU)
    ld de,(_pigDU)
    ld a,(_pigN)
    ld b,a
.check:
    ld a,(ix)
.distance:
    cp a,0
    jr c,.hidden
    ld a,h
    cp a,28
    jr nc,.hidden
    exx
    ld e,a
.tex:
    ld hl,0
    add hl,de
    ld a,(hl)
    or a,a
    jr z,.skip
    ld (bc),a
    inc bc
    ld (bc),a
    ld hl,319
    add hl,bc
    ld (hl),a
    inc hl
    ld (hl),a
    jr .advance
.hidden:
    exx
.skip:
    inc bc
.advance:
    inc bc
    exx
.next:
    add hl,de
    inc c
    bit 2,c
    jr z,.same
    inc ix
    ld c,0
.same:
    djnz .check
    exx
    pop hl
    pop de
    pop bc
    exx
    pop ix
    ret
