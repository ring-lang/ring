? "Start"

l1 = [1,2,3]
r1 = ref(l1)
l2 = [l1]
l2[1] = mk()
l2 = 5
l1 += 1
? l1.x              # 2

? "Done"

func mk

	return new A

class A

	x = 1

	func operator cOp, p

		x++
		return self
