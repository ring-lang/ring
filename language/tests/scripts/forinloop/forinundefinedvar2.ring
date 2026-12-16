? "Start"

try
	for c in undefinedstring
		? "[1] char: " + c
	next
	? "[1] No Error"
catch
	? "[1] Error: " + cCatchError
done

try
	for x in undefinedlist
		? "[2] item: " + x
	next
	? "[2] No Error"
catch
	? "[2] Error: " + cCatchError
done

s = ""
for c in s
	? "[3] Never Printed"
next
? "[3] Empty String: ok"

l = []
for x in l
	? "[4] Never Printed"
next
? "[4] Empty List: ok"

for c in "ab"
	? "[5] char: " + c
next

l = [10, 20]
for x in l
	? "[6] item: " + x
next

? "Done"
