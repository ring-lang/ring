write("mybug_a.ring", "func funa return 7")
write("mybug2_b.ring", "func funb return 8")

try
	eval(`load "mybug_a.ring"
	load "mybug2_b.ring"
	q = (`)
catch
done

eval(`load "mybug_a.ring"`)

try
	? "funa : " + funa()
catch
	? "funa : " + cCatchError
done

try
	eval(`package p1 class New1 x = 5
	q = (`)
catch
done

eval("package p1 class New1 x = 6")

o = new p1.New1
? "x : " + o.x

remove("mybug_a.ring")
remove("mybug2_b.ring")

package p1
	class Old
		a = 1
