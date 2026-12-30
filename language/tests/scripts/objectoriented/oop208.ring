? "Start"

o = new MyClass
o.run()

? "Done"

class MyClass

	func run

		try
			x = new GenError
		catch
			? "Error!"
		done

class GenError

	y = 1/0
