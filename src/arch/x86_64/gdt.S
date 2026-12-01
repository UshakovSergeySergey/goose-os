.section .text
.code64

.global gdtLoadAndFlush
.type gdtLoadAndFlush, @function

// void gdtLoadAndFlush(const arch::gdt::Pointer* gdtr, uint16_t tssSelector)
gdtLoadAndFlush:
    lgdt (%rdi)
    ltr %si

    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs
    mov %ax, %ss

    pop %rdi
    pushq $0x08
    push %rdi
    lretq

.size gdtLoadAndFlush, . - gdtLoadAndFlush
