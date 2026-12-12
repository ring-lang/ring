func main

	? "Start"

	s = "abc"
	x = substr(s, 0.5)
	? "substr(s, 0.5) returned length " + len(x) 

	try
		x = substr(s, 0.5, 1)
		? "substr(s, 0.5, 1) length " + len(x)
	catch
		? "caught: " + cCatchError
	done

	? "Done"
