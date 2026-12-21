? "Start"

myobj = new Base
myobj2 = ref(myobj)
myobj.setList(myobj)      
            
myobj3 = new Base
setAttribute(myobj3, "value", myobj)    

? "before"
x = ringvm_memorylist()    
? "after"

? "Done"

class Base

	aList = [1,2,3]
	value = 0

	func setList p

		aList = p
