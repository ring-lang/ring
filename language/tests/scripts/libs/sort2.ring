func main

	? "Start"

	aList = [new point { v = 3 }, new point { v = 1 }]
	aList = sort(aList, 1, "v")
	aList[1].set(50)
	? "aList[1].v = " + aList[1].v 

	? "Done"

class point

	v = 1

	func set x

		self.v = x
