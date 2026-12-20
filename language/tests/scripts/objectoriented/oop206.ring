? "Start"

try
	new mytest { x = new nosuchclass }
catch
	? cCatchError
done

? "Done"

class mytest

	func braceError

		? "We don't handle New Object errors using braceError()"
