func main

	? "Start"
	try
		x = sort([[1],[2]], 3, "x")
		? "Pass"
	catch
		? "Error: " + cCatchError
	done

	try
		x = sort([[1,2],3], 1)
		? "Pass"
	catch
		? "Error: " + cCatchError
	done

	try
		x = sort([[1,2],[3,4]], 2, "x")
		? "Pass"
	catch
		? "Error: " + cCatchError
	done

	? "Done"
