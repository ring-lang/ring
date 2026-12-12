? "Start"
y = new point {x=10}(1)		# (1) Another statement not a call
? "Done"

? "Start"
x = [1,2]
x[1](2)				# (2) Another statement - Not a call		
? x[1]
? "Done"
x[1]

class point x y z
