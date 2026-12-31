? "Start"

try
	f2()
catch
	? "Error!"
done

? "Done"

func f2

	eval("mk1()")

func mk1

	x = [ 1 , new point { eval("y = 1/0") } , 3 ]

class point
