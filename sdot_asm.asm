section .text
global sdot_asm

sdot_asm:
    xorps xmm0, xmm0
    test ecx, ecx
    jle .done
    
    mov ecx, ecx
    xor rax, rax
    
.loop:
    movss xmm1, [rdx + rax * 4]
    mulss xmm1, [r8 + rax * 4]
    addss xmm0, xmm1
    
    inc rax
    cmp rax, rcx
    jl  .loop

.done:
    movss [r9], xmm0
    ret