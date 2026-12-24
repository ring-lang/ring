? "Start"

s = "abcdefghij"
n = 0
for c in s
	n++
	if n > 3 exit ok
	s += copy("x", 100000)
	? c
	c = "Z"
	? c
next

? len(s)
? n
? c

? "Done"
