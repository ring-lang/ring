func main

	? "Start"

	aList = [1, 2, 3]
	try
		swap(aList, 0.5, 2)
		? "No Error!"
	catch
		? "Runtime Error: " + cCatchError
	done

	? "Done"
