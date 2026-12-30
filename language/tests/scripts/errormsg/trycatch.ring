? "Start"

for k = 1 to 3
	try
		x = apple.size
	catch
		? cCatchError
	done
	try
		? apple
	catch
		? cCatchError
	done
next

? "Done"
