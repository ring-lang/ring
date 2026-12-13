? "Start"

pool = []
x = ref(new Obj) { 
	pool[1] = ref(self) 
}

try
	? len(pool)
	? 1/0
catch
	? cCatchError
end

? "Done"

class Obj

	add(pool,ref(self)) 
