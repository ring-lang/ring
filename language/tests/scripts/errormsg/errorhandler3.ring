? "Start"

? 1/0

? "Done"

func ringvm_errorhandler

	o = new MyClass
	o.clear()
	ringvm_passerror()

class MyClass

	x = 10

	func clear

		self = 0
		x    = 20
