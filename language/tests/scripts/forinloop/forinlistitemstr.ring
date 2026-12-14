? "Start"

a = ["abcdef", 1]
for c in a[1]
	c = "Z"
next
? a[1]

o = new H
for c in o.name
	c = "Z"
next
? o.name

b = [["abcdef"], 1]
for c in b[1][1]
	c = "Z"
next
? b[1][1]

? "Done"

class H
	name = "abcdef"
