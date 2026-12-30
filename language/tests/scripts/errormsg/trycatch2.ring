? "Start"

try
	f()
	raise("NEW ERROR")
catch
	? "right catch " + cCatchError
done

? "Done"

func f
	try
		return 1
	catch
		? "wrong catch"
	done
