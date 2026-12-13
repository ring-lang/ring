? "Start"

for r = 1 to 200
	n = 0
	for x in grow(r % 7)
		n++
		if r % 10 = 0 callgc() ok
	next
	if n != r % 7 ? "FAIL n=" + n + " r=" + r exit ok
next

? "r = " + r
? "n = " + n

? "Done"

func grow k

	l = []
	for i = 1 to k l + i next
	return l
