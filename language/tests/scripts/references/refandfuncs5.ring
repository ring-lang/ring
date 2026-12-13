? "Start"
pool = []
o = ref(new Obj)
pool[1] = ref(o)
? o.v
? "Done"

class Obj

	v = 7
	add(pool,ref(self))
