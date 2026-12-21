? "Memory: " + ringvm_ismempool()
for t=1 to 110000
	test()
end
? "Memory: " + ringvm_ismempool()

func test

	l = list(100)
	for i = 1 to 5
		l[i] = i
	next
	o = new K
	for i = 1 to 5
		o += l
	next

	x = 5
	n = 0
	for i = 1 to 5
		try
			x += o
		catch
			n++
		done
	next

class K
	n = 0
	func operator cOp, p
		n++
		return self
