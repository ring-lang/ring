? "Start"

? :one
try
	x = fclose([])
catch
	? cCatchError
done

? :two
try
	x = fread([1,2,3], 5)
catch
	? cCatchError
done

? :three
try
	x = ring_state_runcode([1], "x = 1")
catch
	? cCatchError
done

? :four
try
	x = 1 / 0
catch
	? cCatchError
done

? :five
try
	raise("ERROR")
catch
	? cCatchError
done

? "Done"
