? "Memory: " + ringvm_ismempool()
for t=1 to 110000
	test()
end
? "Memory: " + ringvm_ismempool()

func test

	myobj = new A

class A

	for x in myobj
		exit
	next

	func operator cOperator,Para

		return 5
