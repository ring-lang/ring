func main

	? "Start"
	o = new point { 100 = y = 200 }
	o { y=100 }
	? o
	o { 
		? 100 = y  
		? y = 100
		? 100 = y = 100
		? 100 = y = 1
		? 1 = ( y = 100 )
	}
	? "Done"

class point x y z
