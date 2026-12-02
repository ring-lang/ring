o = new A
o.x = (new B()).twice(2) 
o.x = new B().twice(4) 
? "after new B().twice(4): x = [" + o.x + "]  stored = " + o.stored
o { x = new B().twice(8) }
? "after new B().twice(8): x = [" + o.x + "]  stored = " + o.stored

o.x = new B().nothing()
? "method returning nothing: x = [" + o.x + "]  stored = " + o.stored

o.x = twice(5)
? "plain call twice(5):      x = [" + o.x + "]  stored = " + o.stored

o.x = new B
o.x = new B()
o.x = new B() { twice(2) }
? o.stored

myobj = new B()
o.x = myobj.twice(3)
? o.stored

func twice n
	return n * 2

class A
	x = "start"
	stored = 0
	func setx v
		? "From SetX() function - Setter"
		stored = v

class B
	func init
		return self
	func twice n
		? "From Twice() function: " + (n*2)
		return n * 2
	func nothing