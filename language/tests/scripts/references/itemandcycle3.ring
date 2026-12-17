? "Start"

o1 = new A
o3 = new A
aList = [1,2,3]
r1 = ref(aList)
r2 = ref(o1)
aList2 = [aList, aList]
aList2[2] = o1
o1.l = o1
aList[2] = aList
o2 = aList2[2]
o3.l = o2.l
aList2 = o3.getl()
r1 = ref(o2.l)
aList[2] = o3.l

? "Done"

class A
	x = 1
	l = [1,2,3]
	func getl
		return l
