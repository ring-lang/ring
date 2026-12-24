? "Start"

s = "abcdefghij"
n = 0
for c in s
	n++
	if n > 3 exit ok
	? c
	s += copy("x", 100000)
	x = c
	? x
next

? len(s)
? n
? c

? "Done"
