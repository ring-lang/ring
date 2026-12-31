# Errors and try/catch inside a ringvm_settrace() function

nCount = 0 
nFail  = 0

# A try/catch inside the trace function
ringvm_settrace("mytrace()")
run()
ringvm_settrace("")

? "Result : " + (nCount > 0)

# An error in the trace function while the traced code is inside try

ringvm_settrace("mytrace()")
try
	nFail = 1
	? "Still Running"
catch
	? "Error!"
done

func run

	value = 5
	? "Value : " + value

func mytrace

	nCount++

	if nFail
		nFail = 0
		raise("error in trace")
	ok

	try
		x = 1/0
	catch
	done
