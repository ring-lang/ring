? "Start"

aList = [1,2]
b = ref(aList)
aList[1] = aList
b = 0
c = [3]
d = ref(c)
aList[1] = d
? len(aList)

aList2 = [1,[2,3]]
r = ref(aList2)
aList2[2] = aList2
r = 1
q = [9]
rq = ref(q)
aList2[2] = rq
? len(aList2)

aList3 = [1,2]
r3 = ref(aList3)
aList3[1] = aList3
r3 = 1
z = [7]
rz = ref(z)
aList3[1] = rz
z = 0
? len(aList3)

? "Done"
