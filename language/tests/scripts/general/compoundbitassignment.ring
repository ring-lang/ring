? "Start"

a = 2 ** 40
b = a
b &= a
? "and:   " + b + "  plain: " + (a & a)
b = a
b |= 1
? "or:    " + b + "  plain: " + (a | 1)
b = a
b ^= 1
? "xor:   " + b + "  plain: " + (a ^ 1)
b = 1
b <<= 40
? "shl:   " + b + "  plain: " + (1 << 40)
b = 2 ** 40
b >>= 4
? "shr:   " + b + "  plain: " + (2 ** 40 >> 4)
b = 3000000000
b &= 3000000000
? "and32: " + b + "  plain: " + (3000000000 & 3000000000)
l = [2 ** 40]
l[1] &= 2 ** 40
? "item:  " + l[1] + "  plain: " + (2 ** 40 & 2 ** 40)

? "Done"
