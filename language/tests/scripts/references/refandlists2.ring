? "Start"

o1 = new A
o2 = new A
o2.x = 5
r2 = ref(o1)
l3 = [o1, o2]       # item 1 shares the object of o1
l3[1] = o2          # writes through into the shared object
l3 = 5              # frees the list and the item
? o1.getx()         # 5
o1 += 1             # operator overloading uses the self pointer
? o1.x              # 6

? "Done"

class A

	x = 1

	func getx

		return x

	func operator cOp, p

		x++
		return self
