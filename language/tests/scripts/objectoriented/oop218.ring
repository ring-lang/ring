? "Start"

myobj  = new MyClass  
myobj2 = new MyClass2
nCount = 0

for i = 1 to 100000

	try
		myobj {
			y = 1
		}
	catch
		nCount++
	done

	try
		myobj2 { nofunc() }
	catch
		nCount++
	done

next

? nCount

? "Done"

class MyClass

	func braceNewLine

		x = 1/0

class MyClass2

	func braceError

		x = 1/0
