? "Start"

aList = [1,2,3]
r1 = ref(aList)
aList[2] = aList
r1 = 0
aList2 = [5,6]
r2 = ref(aList2)
aList[2] = r2
? len(aList)
? len(aList[2])

? "Done"