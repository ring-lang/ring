nResult = 0
for i = 1 to 300
	x = [i, [2, [3, test()], 4], 5]
	if x[2][2][2] = 5 and x[2][3] = 4 and x[3] = 5 and x[1] = i
		nResult++
	ok
next

? "Result: " + nResult + " of 300"

func test

	try
		o = new bad
	catch
	done

	return 5

class bad

	y = 1 / 0
