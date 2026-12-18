aList = [[1,2],[3]]
r = ref(aList)
aList[2] = aList
? dumpv(aList)

func dumpv v
	if islist(v)
		cR = "["
		for i = 1 to len(v)
			cR += dumpv(v[i]) + ","
		next
		return cR + "]"
	ok
	return "" + v
