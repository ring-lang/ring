? "Memory: " + ringvm_ismempool()
for t=1 to 110000
	test()
end
? "Memory: " + ringvm_ismempool()

func test

	aList = []
	aList + new A

class A

	for x in aList
	next
