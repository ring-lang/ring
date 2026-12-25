func main

	? "Start"

	aList = [new point { v = 10 }, new point { v = 20 }]
	swap(aList, 1, 2)
	aList[1].set(99)
	? "aList[1].v = " + aList[1].v 
	? "aList[2].v = " + aList[2].v 

	? "Done"


class point

	v = 1

	func set x

		self.v = x
