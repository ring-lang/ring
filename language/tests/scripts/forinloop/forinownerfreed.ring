func main

	? "Start"
	o2 = new H
	for i = 1 to 10 o2.items + new P(i) next
	for o in o2.items
		o2 = new H
		? o.v
	next
	? "Done"

class P

	v = 0

	func init a

		v = a
		return self

class H

	items = []