? "Start"
aList = [0]
? "before"
aList[1] = [1,2,test(),3]
? "after"
? aList
? "Done"

func test
	? :wow
	del(aList, 1)
	callgc()
	return 4
