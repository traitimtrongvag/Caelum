BITS 32

section .text
global cpu_sse_probe_asm
global cpu_sse2_probe_asm
global cpu_fpu_state_probe_asm

cpu_sse_probe_asm:
    xorps xmm0, xmm0
    movd eax, xmm0
    test eax, eax
    sete al
    movzx eax, al
    ret

cpu_sse2_probe_asm:
    mov eax, 0xCA31C0DE
    movd xmm0, eax
    pshufd xmm0, xmm0, 0
    movd eax, xmm0
    cmp eax, 0xCA31C0DE
    sete al
    movzx eax, al
    ret

cpu_fpu_state_probe_asm:
    sub esp, 8
    fnstcw word [esp]
    stmxcsr dword [esp + 4]
    movzx eax, word [esp]
    cmp eax, 0x037F
    jne .invalid
    cmp dword [esp + 4], 0x1F80
    jne .invalid
    mov eax, 1
    jmp .done
.invalid:
    xor eax, eax
.done:
    add esp, 8
    ret

section .note.GNU-stack noalloc noexec nowrite progbits
