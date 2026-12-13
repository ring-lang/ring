? :start
for v=1 to 100
	aList = list(128)
	for i in aList
		swap(aList,1,3)
		aList = NULL
		? i
	next
next
?:done