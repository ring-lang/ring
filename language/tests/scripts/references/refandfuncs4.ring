? "Start"
pool = []
l = ref([1,2,3])
x = ref(l)
? len(l)
o = ref(ref(new Obj))
x2 = ref(o)
? o.v
o2 = ref(new Obj)
pool[1] = ref(o2)
? o2.v
? "Done"

class Obj

	v = 7
	add(pool,ref(self))
