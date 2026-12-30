? "Start"

o = new myclass
o.run()

? "Done"


class myclass

	items = [10,20]

	func run

		for x in self
		next

		y = srandom(1)
		? "y=[" + y + "]"

		for x in self
			? x
		next

	func operator op, v
		if op = "len"
			return 2
		ok
		return items[v]
