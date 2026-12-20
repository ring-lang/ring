? "Start"

o = new c
? len(attributes(o))
l = ["Age2", "Size2"]
addattribute(o, l)
? l[1] + " " + l[2]
? len(attributes(o))

try
	addattribute(o, "Name")
catch
	? cCatchError
done

? len(attributes(o))

? "Done"

class c
	name = "x"
