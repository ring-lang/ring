t1 = clock()
nCount = 0
for t=1 to 100_000
	for m in [1:10,1:50,1:100]
		nCount++
	next
next
t2 = clock()
nSec = (t2-t1)/clocksPerSecond()
? nCount
if nSec < 1
	? "PASS"
else
	? "FAIL"
ok
