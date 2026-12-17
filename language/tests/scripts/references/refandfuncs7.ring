? "Start"

items = [1,2,3,4,5,6,7,8,9]
C = [[1,2],[3]]
r = ref(C)
for i = 1 to 5
	x = items[3]
next
items + C
? len(items)

items = [1,2,3,4,5,6,7,8,9]
for i = 1 to 5
	x = items[3]
next
ringvm_genarray(items)
? len(items)
ringvm_genarray(items)
? items[2]

? "Done"
