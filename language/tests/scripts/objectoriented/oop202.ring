o = new c

try
	addmethod(o, "Hello", "f")		# The class already has the method hello
catch
	? cCatchError
done

? len(methods(o))

try
addmethod(o, "HELLO", "f")
catch
	? cCatchError
done

? len(methods(o))
? ismethod(o, "hello")
? o.hello()

func f
	return 7

class c
	func hello
		return 5
