func main

	n = [3,1,2]
	? "variable arg      : " + f(n)                     	
	? "literal arg       : " + f([3,1,2])               
	? "script func arg   : " + f(mk())                  
	? "sort() arg        : " + f(sort([3,1,2]))         
	? "str2list() arg    : " + f(str2list("a" + nl + "b"))
	? "list(2) arg       : " + f(list(2))

func f got

	got = 5
	return got

func mk
	return [3,1,2]
