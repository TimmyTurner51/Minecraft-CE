; Materialize each coordinate in one pass. Local lengths are small
; signed integers and a model basis component is between -128 and 128.
assume adl=1
section .text
public _partVerts,_boxVerts
extern _mobAxes,_mobOrigin

; HL = base, BC, DE = first two edges. Use the third edge for the
; return trip through the box. Output order matches the face indices.
macro corners offset
    ld (iy+offset),hl
    add hl,bc
    ld (iy+offset+9),hl
    add hl,de
    ld (iy+offset+27),hl
    or a,a
    sbc hl,bc
    ld (iy+offset+18),hl
    pop de
    add hl,de
    ld (iy+offset+54),hl
    add hl,bc
    ld (iy+offset+63),hl
    ld hl,(iy+offset+9)
    add hl,de
    ld (iy+offset+45),hl
    ld hl,(iy+offset)
    add hl,de
    ld (iy+offset+36),hl
end macro

_boxVerts:
    push ix
    ld ix,0
    add ix,sp
    ld iy,(ix+6)
    repeat 3
        ld de,(ix+36+3*(%-1))
        push de
        ld hl,(ix+9+3*(%-1))
        ld bc,(ix+18+3*(%-1))
        ld de,(ix+27+3*(%-1))
        corners 3*(%-1)
    end repeat
    pop ix
    ret

; Return a signed product in BC. Input scale fits one signed byte.
macro product component,arg,signedArg
    local positive,ready,nonnegative,finish,done
    ld bc,(_mobAxes+component)
    ld a,(ix+arg)
    if signedArg
        or a,a
        jr z,finish
        jp p,positive
        neg
        ld b,a
        ld a,c
        neg
        ld c,a
        ; Flipping the sign of -128 needs the original sign bit.
        ld a,(_mobAxes+component+1)
        cpl
        jr ready
    positive:
    end if
    ld a,c
    or a,a
    jr z,finish
    ld b,(ix+arg)
    ld a,(_mobAxes+component+1)
ready:
    or a,a
    jr z,nonnegative
    ld a,c
    neg
    ld c,a
    mlt bc
    push hl
    ld hl,0
    or a,a
    sbc hl,bc
    push hl
    pop bc
    pop hl
    jr done
nonnegative:
    mlt bc
    jr done
finish:
    ld bc,0
done:
end macro
_partVerts:
    push ix
    ld ix,0
    add ix,sp
    ld iy,(ix+6)
    macro component k
        ld hl,(_mobOrigin+k)
        product k,9,1
        add hl,bc
        if k
            product 9+k,12,0
            add hl,bc
        end if
        product 18+k,15,1
        add hl,bc
        product 18+k,24,0
        push bc
        if k
            product 9+k,21,0
            push bc
            pop de
        else
            ld de,0
        end if
        product k,18,0
        corners k
    end macro
    component 0
    component 3
    component 6
    pop ix
    ret
