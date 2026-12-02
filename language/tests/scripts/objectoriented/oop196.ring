obj = new point { x=10 y=20 z=30 }
? obj

obj = (new point) { x=100 y=200 z=300 }
? obj

func main

	oCont = new container 
	oCont.value = new point(){x=1000 y=2000 z=3000}.test(oCont.value)
	? "After assignment and setter"
	? type(oCont.value)
	? oCont.value
	
class container

	value = "Welcome"

	func setValue vValue

		? "Hello from SetValue() method - Setter"
		? "Type Before: " + type(value)
		? "Value: " + value
		value = vValue
		? "Type After: " + type(value)
		? "Value: " + value

class point x y z

	func init 
		return self

	func test oObj
		? "Hello from test() method"
		return "Message from test() method"