? "Start"

i = 0
while i < 2000
	i++
	f()
end

? i

? "Done"

func f
	o = new point
	o { return 1 }

class point

	x y z