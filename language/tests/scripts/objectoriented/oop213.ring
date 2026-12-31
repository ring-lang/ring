? "Start"

f1 = func { return new C }
f2 = func { return [1,2] }
? "name: " + call f1().name
x = call f2()[1] + 5
? "x: " + x
call f1() { ? name }

? "Done"

class C

	name = "Ring"
