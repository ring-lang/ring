v = 10
for t in myfunc()
	? t
next

for t in 1:5
	? t
next

func myfunc
	v--
	return [v]