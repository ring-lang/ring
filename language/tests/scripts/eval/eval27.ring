? "Start"

r = gl()
z = [5,6]
? "after list in function : " + len(z)

x = 10 + len([eval("q = (")])
z = [5,6]

? "after list in expression : " + len(z)

for i = 1 to 3
	eval("q = (")
next

? "Done"

? "after loop : " + i

func gl

	return [eval("q = ("), 7]

func ringvm_errorhandler

	? "error: " + cCatchError
	ringvm_passerror()
