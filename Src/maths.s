// Math routines for Calculator app
.syntax unified
.cpu cortex-m33
.thumb

.section .text

// uint32_t Increment(uint32_t num);
.global Increment
.type Increment, %function
Increment:
    add     r0, r0, #1
    bx      lr

// uint32_t Decrement(uint32_t num);
.global Decrement
.type Decrement, %function
Decrement:
    sub     r0, r0, #1
    bx      lr

// uint32_t Multiply(uint32_t num1, uint32 num2);
.global Multiply
.type Multiply, %function
Multiply:
    mul     r0, r1, r0
    bx      lr

// uint32_t Divide(uint32_t num1, uint32 num2);
.global Divide
.type Divide, %function
Divide:
	sdiv r0, r0, r1
    bx      lr

.global Add
.type Add, %function
Add:
    add r0, r0, r1
    bx lr


.global Subtract
.type Subtract, %function
Subtract:
    sub r0, r0, r1
    bx lr

// uint32_t GCD(uint32_t num1, uint32 num2);
.global GCD
.type GCD, %function
GCD:
    cmp     r1, #0
    beq     return_a          @ gcd(a,0) = a

    udiv    r2, r0, r1        @ q = a / b
    mls     r3, r2, r1, r0    @ r = a - q*b  (remainder)

    cmp     r3, #0
    beq     return_b          @ if remainder == 0 -> gcd = b

    push    {lr}
    mov     r0, r1            @ a' = b
    mov     r1, r3            @ b' = r
    bl      GCD
    pop     {lr}
    bx      lr

return_a:
    bx      lr                @ r0 already = a

return_b:
    mov     r0, r1
    bx      lr


.global Fibonacci
.type Fibonacci, %function
Fibonacci:
    cmp     r0, #2
    ble     fib_base

    push    {r1, r2, lr}
    mov     r1, r0            @ save n

    sub     r0, r1, #1        @ r0 = n - 1
    bl      Fibonacci
    mov     r2, r0            @ r2 = fib(n-1)

    sub     r0, r1, #2        @ r0 = n - 2
    bl      Fibonacci         @ r0 = fib(n-2)

    add     r0, r0, r2        @ r0 = fib(n-1) + fib(n-2)
    pop     {r1, r2, lr}
    bx      lr

fib_base:
    mov     r0, #1
    bx      lr




.global Factorial
.type Factorial, %function
Factorial:
    cmp r0, #2
    blo done          @ factorial(0)=1, factorial(1)=1

    mov r1, r0        @ counter
    mov r0, #1        @ result = 1

loop:
    mul r0, r1, r0    @ result *= r1
    sub r1, r1, #1
    cmp r1, #1
    bgt loop

done:
    bx lr

.global Sort
.type Sort, %function
Sort:
    push {r4, r5, r6, lr}     @ save registers

    cmp r1, #1                @ if length < 2, nothing to sort
    bls sort_done

    mov r4, r1                @ outer loop counter (n)
outer_loop:
    subs r4, r4, #1           @ r4 = r4 - 1
    beq sort_done             @ if r4 == 0, finished
    mov r5, r4                @ inner loop counter
    mov r6, r0                @ r6 = base pointer each iteration

inner_loop:
    ldr r2, [r6]              @ r2 = arr[i]
    ldr r3, [r6, #4]          @ r3 = arr[i+1]

    cmp r2, r3
    bls no_swap               @ if arr[i] <= arr[i+1], skip

    @ swap arr[i] and arr[i+1]
    str r3, [r6]
    str r2, [r6, #4]

no_swap:
    adds r6, r6, #4           @ move to next element (i++)
    subs r5, r5, #1
    bne inner_loop

    b outer_loop

sort_done:
    pop {r4, r5, r6, lr}
    bx lr


// Average: Find the mean value of an array of numbers (max 10 items).
// Returns scaled average in r0 (integer*10 + decimal digit).
.global Average
.type Average, %function
Average:
    mov     r2, #0          @ r2 = sum = 0
    mov     r3, r1          @ r3 = count
    mov     r4, r0          @ r4 = base pointer

avg_loop:
    ldr     r5, [r4], #4    @ load element, increment pointer
    add     r2, r2, r5      @ sum += element
    subs    r3, r3, #1
    bne     avg_loop

    mov     r0, r2          @ r0 = sum
    mov     r6, #10         @ r6 = 10
    mul     r0, r0, r6      @ r0 = sum * 10

    udiv    r0, r0, r1      @ r0 = (sum * 10) / count
    bx      lr



