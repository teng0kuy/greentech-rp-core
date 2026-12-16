.intel_syntax noprefix

.text
.globl gt_hook_stub
gt_hook_stub:
    pushfq
    push rax
    push rcx
    push rdx
    push r8
    push r9
    push r10
    push r11
    sub rsp, 0x28
    mov rcx, qword ptr [rsp + 0x50]   /* saved original RCX = button (CL) */
    call gt_on_respond
    add rsp, 0x28
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdx
    pop rcx
    pop rax
    popfq
    jmp qword ptr [rip + gt_trampoline]
