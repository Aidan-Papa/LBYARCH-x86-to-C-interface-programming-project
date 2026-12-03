; ---------------------------------------------------------------------------
; dotprod.asm  -  x86-64 (MASM / ml64) dot-product kernel
;
;   void dot_asm(long long n, const double *A, const double *B, double *sdot);
;
; Microsoft x64 calling convention:
;   RCX = n        (integer length of the vectors)
;   RDX = A        (pointer to double A[n])
;   R8  = B        (pointer to double B[n])
;   R9  = sdot     (pointer to the double that receives the result)
;
; Uses only scalar SIMD registers (XMM0, XMM1) and scalar SIMD
; floating-point instructions (CVTSI2SD, MOVSD, MULSD, ADDSD).
; XMM0/XMM1/RAX are volatile, so nothing needs to be saved/restored.
; ---------------------------------------------------------------------------

.code

PUBLIC dot_asm

dot_asm PROC
    xor      eax, eax               ; rax = i = 0
    cvtsi2sd xmm0, rax              ; xmm0 = sum = 0.0 (scalar convert, no packed ops)

    test     rcx, rcx               ; if (n <= 0) skip loop
    jle      done

loop_top:
    movsd    xmm1, qword ptr [rdx + rax*8]   ; xmm1 = A[i]
    mulsd    xmm1, qword ptr [r8  + rax*8]   ; xmm1 = A[i] * B[i]
    addsd    xmm0, xmm1                      ; sum  += A[i] * B[i]
    inc      rax                             ; i++
    cmp      rax, rcx
    jl       loop_top                        ; while (i < n)

done:
    movsd    qword ptr [r9], xmm0   ; *sdot = sum
    ret
dot_asm ENDP

END
