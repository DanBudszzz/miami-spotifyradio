.text
.global radio_name_hook
radio_name_hook:
 cmpl $0xfd094486,%esi
 jne original
 leaq NAME_OBJECT(%rip),%rax
 ret
original:
 pushq %rbp
 movq %rsp,%rbp
 pushq %r15
 pushq %r14
 jmp NAME_RETURN
.org 0x50
.global radio_name_copy
radio_name_copy:
 movq 8(%rdi),%rax
 movq %rax,24(%rdx)
 movl $1,%eax
 ret
.org 0x70
.global radio_name_zero
radio_name_zero:
 xorl %eax,%eax
 ret
