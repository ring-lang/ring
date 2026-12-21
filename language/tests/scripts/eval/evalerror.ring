? "Start"

for i = 1 to 3
	try
		eval("func bad" + i + " { return " + i + " } x = = 5")
	catch
	done
next

eval("func good1 { return 'good1 code' }")

try
	? bad1()
catch
	? "bad1 failed (expected): " + cCatchError
done

try
	? bad3()
catch
	? "bad3 failed (expected): " + cCatchError
done

try
	eval("func myf { ? 'myf runs' } x = = 5")
catch
done

eval("? 'another eval works'")

try
	myf()
catch
	? "myf failed (expected): " + cCatchError
done

? "Done"
