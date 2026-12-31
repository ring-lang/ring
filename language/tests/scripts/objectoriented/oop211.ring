myobj = new MyClass
myobj2 = new Other

f = func o {
	try
		o.secret()
	catch
		? "denied"
	done
}

addmethod(myobj,"go",f)
addmethod(myobj2,"go",f)

myobj.go(myobj)
myobj2.go(myobj)

class MyClass

	private

	func secret

		? "Secret!"

class Other
