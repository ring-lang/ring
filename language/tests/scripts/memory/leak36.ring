? "Memory: " + ringvm_ismempool()
for t=1 to 110000
	test()
end
? "Memory: " + ringvm_ismempool()

func test
	aList = [1]
	aList2 = [2]
	for i = 1 to 3
		try
			f(ref(aList), ref(aList2))
		catch
		done
	next

func f a, b, c
	return a
