myobj = new point { x=10 y=20 z=30 ? myobj }

aList = [
		1,2,3,
		new point {x=100 y=200 z=300 ? aList[1] ? aList[2] ? aList[3] }, 
		new point { ? aList[4] } # Print prev. object	
	] 

myobj + [1,2,3]

myobj += 10

myobj += [1,2,3]

class point x y z

	func operator cOP, vValue

		? "operator overloading..."
		? "Operator: " + cOP
		? "Value: " ? vValue