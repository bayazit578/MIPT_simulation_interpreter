li x1, 0
li x2, 12
li x4, 0
li x5, 28
li x6, 120
li x7, 0
j target
target:
li x0, 1
bne x4, x7, 1
j warm
bne x0, x7, 1
j success
j fail
warm:
addi x1, x1, 1
beq x1, x2, 1
j target
ld x3, [x6, 0]
st x3, [x5, 0]
li x4, 1
j target
success:
li x0, 0
li x7, 66
sysc 0
li x7, 93
sysc 0
fail:
li x0, 1
li x7, 66
sysc 0
li x7, 93
sysc 0
li x0, 0
