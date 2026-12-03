/* Names lookup hook (site 0x1F6B340, cave 0xE803400 in the own block). For key 0xFD094486 (the hidden station that
   becomes Custom) it runs the game's own lookup and records the real text object (CAP_OBJ) and a hit count, then
   returns that object unchanged. The payload swaps the object's string pointer to its own "Custom~n~<song>" buffers
   (VI-Patch ri_label, method from lowbit's viradio). Every other key goes straight to the original code. */
.text
.global radio_name_hook
radio_name_hook:
 cmpl $0xfd094486,%esi
 jne original
 subq $8,%rsp
 call original
 addq $8,%rsp
 movq %rax,CAP_OBJ(%rip)
 lock incl CAP_HITS(%rip)
 ret
original:
 pushq %rbp
 movq %rsp,%rbp
 pushq %r15
 pushq %r14
 jmp NAME_RETURN
