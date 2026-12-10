test1()
test2()
test3()
test4()
test5()

func test1

	s = ""
	for i = 1 to 50 s += "cpu 1 2 3" + nl next
	n = 0
	for scan = 1 to 300
		for line in str2list(s)
			k = 0
			while k < 3
				k++
				n += len(line)
			end
		next
	next
	? n

func test2

	s = "a" + nl + "b" + nl + "c"
	n = 0
	w = 0
	while w < 400
		w++
		for x in str2list(s)
			k = 0
			do k++ n += len(x) again k < 3
			for y in str2list(s)
				n += 1
			next
		next
	end
	? n

func test3

	s = "a"+nl+"b"+nl+"c"
	n = 0
	for scan = 1 to 300
		for line in str2list(s)
			k = 0
			while k < 3 k++ end
			n++
		next
	next
	? n

func test4

	s = "a"+nl+"b"+nl+"c"
	n = 0
	for scan = 1 to 300
		for line in str2list(s)
			for j = 2 to 4 k = j next
			n++
		next
	next
	? n

func test5

	o = new Q
	for i = 1 to 3 for x in o.items x++ next next
	? o.items
	for x in o.getitems() x++ next      
	? o.items
	m = [[1,2],[3,4]]
	for r = 1 to 3 for row in m[2] row *= 2 next next
	? m
	l = [1,2,3]
	for x in l if x = 2 del(l, 3) ok next   
	? l
	n = 0
	for i = 1 to 500 for x in [1,2,3] n += x next for y in str2list("") n++ next next
	? n
	for i = 1 to 100
	for x in str2list("a"+nl+"b"+nl+"c") if x = "b" exit ok next
	next
	? x
	try for x in nothing_here() next catch ? "caught" done

class Q
	items = [1,2,3]
	func getitems return items
