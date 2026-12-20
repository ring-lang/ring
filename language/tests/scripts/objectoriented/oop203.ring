? "Start"

o = new c
setAttribute(o, "items", o.items)		# The same list
? len(o.items)

o2 = new c
setAttribute(o2, "items", o2.items[2])		# A sub-list of the attribute
? len(o2.items)
? o2.items[1]

? "Done"

class c
	items = [[1,2],[3,4,5]]
