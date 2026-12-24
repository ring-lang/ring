? "Start"

aList = list(2,3)
for i = 1 to 3 aList[1][i] = i next
test( aList, aList[1])

? "Done"

func test p1,p2
	p1 = NULL
	? p2
