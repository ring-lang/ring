func main

	? "Start"

	for o in [new base, new child]
		o.run()
	next

	? "Done"

func helper

	? "Global"

class base

	func run

		helper()

class child from base

	func helper

		? "Child"
