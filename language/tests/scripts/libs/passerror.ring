# ringvm_passerror() doesn't pass Stack Overflow Error (This is the expected behavior)

myfunc()

func myfunc

	myobj = new MyClass
	myobj { myfunc() }

func ringvm_errorhandler

	? "Error Handler!"
	ringvm_passerror()

class MyClass
