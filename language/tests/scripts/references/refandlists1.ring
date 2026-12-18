? "Start"

l1 = [1,2,3]
r1 = ref(l1)
o2 = l1
v = o2 + l1
l1[4] = mk()
l1 + mk()

? "Done"

func mk

	return new A

class A

	x = 1

	func operator cOp, p

		x++
		return self
